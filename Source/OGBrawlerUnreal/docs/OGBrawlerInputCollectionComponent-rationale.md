<!-- SPDX-License-Identifier: BUSL-1.1 -->
# `OGBrawlerInputCollectionComponent.h` and `.cpp` — rationale

`UOGBrawlerInputCollectionComponent` is a local player's input on Unreal: the device plumbing around og-brawler's
`brawlerInputCollection::BrawlerInputCollection` (`OGBrawler/InputMapping/BrawlerInputCollection.h`), which it holds as
`m_input`. og-brawler-bevy task 17a (2026-12-02) moved the sample, its mailbox, the staging, the latch rules, the
mouse-aim projection and both `PlayerInput` builds down; their rationale is og-brawler's
`BrawlerInputCollection-rationale.md`. This file is what stayed: the bindings, the device reads, the engine queries, and
where in the frame each call is made. The prohibitions are in `OGBrawlerInputCollectionComponent-guards.md`.

## 1. Set-up

* **`initializeTranslator`** builds the input translator with the owning actor as outer and og-brawler's default game
  mapping (`dInput::gameMapping::buildDefaultContext`). The character calls it from `SetupPlayerInputComponent`, before
  its own `addInputMappingContextForController` call there.
* **`addInputMappingContextForController`** adds the translator's mapping context to the controller's local player's
  Enhanced Input subsystem; it does nothing without a player controller or a subsystem, and adding it again is harmless.
  The character calls it from `BeginPlay`, `PossessedBy`, `OnRep_Controller` and `SetupPlayerInputComponent`, so the
  context lands whatever the possession order.
* **`setupBindings`** binds every action to this component, once, from the character's `SetupPlayerInputComponent`
  after `initializeTranslator`. It also marks the collection bound (`setBound`): an unbound component's builds return
  the neutral input.
  * Move, MoveStick, HoldGuard and both attacks are bound on Triggered and Completed, so a release writes the released
    value. The Aim action too (guard G-02).
  * Look is bound on Triggered and None.
  * BlockLook (guard G-03), the four movement-scheme shortcuts and the controls legend are bound on Started only: one
    edge per press, no auto-repeat. The legend (og-brawler-controls-hud task 4; H and the gamepad's View button) flips
    the HUD's `OGBrawler.ControlsLegend` console variable through `controlsHudUImpl::toggleLegend` and nothing else; no
    `PlayerInput` reads it.
  * The Jump action is still in og-brawler's mapping (Space and the gamepad's bottom face button), but nothing binds it:
    its binding to the engine's movement component went with movement-sim task 15, and since task 19 this pawn derives
    from `APawn`, so there is no inherited `Jump()` to bind. When jump returns (movement-sim task 21) it becomes a bit in
    the synced input's flags byte, where only bit 0 (hold guard) is assigned; see og-brawler's
    `BrawlerSyncedPlayerInput-rationale.md`.

## 2. The frame

Unreal calls og-brawler's collection from the same functions, at the same points in the frame, as before task 17a.

1. **The device events** (Enhanced Input, on the game thread, before the character ticks) call the handlers (§3).
2. **`updateGameThreadCache`**, from the character's `Tick` once per frame (the engine's default tick group,
   TG_PrePhysics; the character sets none). After the owner check it takes the frame's stamp, the latency-budget hop H1
   start (`BrawlerSessionGameUImpl-rationale.md` §2): `inputSampledStamp` returns `FPlatformTime::Seconds()` while
   `OG_LATENCY_BUDGET_DIAGNOSTICS` is 1 and 0 otherwise, so the call site carries no `#if`. Then
   `refreshGameThreadCaches` (§5) writes the frame's camera forward and mouse aim, and finally `stageSample` stages the
   sample with that stamp and `loadRoutingSettings()`, whichever of the refresh's returns was taken (a missing
   controller or look mode still wrote a zero aim). The staging is after the refresh, never inside it or before it.
   The two engine queries it replaced, resolveCameraForward and resolveMouseAim, had no caller and went with
   og-input-latency task P5-15.
3. **`publishSample`**, from the session's `sampleInput` hook (`BrawlerSessionHooksUImpl`), which the tick driver runs
   first in its `startFrame`, before the pump (`UETickDriverHost`'s start tick, TG_StartPhysics). Game thread only: a
   `checkf` here, and og-brawler's own one-producer `OG_CHECK`.
4. **`buildPlayerInput`**, once per sim tick on the step's thread (§4).
5. **`buildLatestVisualizationInput`**, at render rate, for the local character's visualization.

The routing settings are loaded at each call (`brawlerInputCollection::loadRoutingSettings()`), as the globals were
loaded at each read before: the scheme shortcuts and the console variables write them on the game thread.

## 3. The handlers

Each handler reads the device value and hands it to the collection. What stays here is the device's convention.

* **`onMove`** stores (X, −Y): key-up (W, D-pad up) gives +Y here, flipped to the shared "up = −Y in storage"
  convention. No clamp: the summed length can exceed 1 (W+D, or keys plus the left stick), and the routing clamps the
  sum it uses to the unit disk. WASD and the D-pad both feed the Move action (og-brawler's `GameInputMapping.cpp`; the
  left stick is MoveStick), so the handler asks the player controller whether a D-pad direction is held and passes that
  to `noteMoveKeys`; with no player controller it passes nothing, and the latch is left alone (guard G-01). Since task
  17a the D-pad is queried on every Move event, not only on a pressed one; the query has no side effect.
* **`onMoveStick`** stores (X, −Y), as `onMove` does: the left stick gives +Y for stick-up.
* **`onAim`** stores the right stick as it arrives: the right stick gives −Y for stick-up. Each handler compensates for
  its own stick, so downstream code sees one convention (stick-up = −Y in storage), and `routeSticks` can hand either
  stick to either role without a per-stick sign flip. (The two sticks' engine-side signs are the handlers' authors'
  finding; task 17a did not re-read the engine's gamepad code. og-brawler's mapping binds both sticks without a modifier.)
* **`onLook`** adds the mouse value to `m_lookStick`: it is a per-evaluation displacement, and `consumeLookStick` drains
  the sum once per character `Tick` (og-attackstatetransition-cleanup task 9). It feeds the camera, not the sim.
* **`onBlockLook`** toggles look mode (5 and the gamepad's top face button; og-attackstatetransition-cleanup task 12, a
  toggle, not a held button). Each pawn's component starts with it off.
* **`onHoldGuard`, `onLeftAttack`, `onRightAttack`** set the buttons. Hold guard is Left Shift and the gamepad's left
  bumper.
* **The scheme shortcuts** (7, 8, 9, 0) set `dAttackMachineSimulation::g_movementScheme` to the scheme of their own entry
  in the control-mode table, the entry the controls HUD lights (og-brawler-controls-hud task 4), so a key and its row
  cannot disagree. og-brawler-tests' `BrawlerControlsHudTextsTest.cpp` pins the table. A missing entry trips the
  `ensure` outside Shipping and leaves the scheme unchanged.

## 4. The three `PlayerInput` sources (D5.4, og-netcode-v2 T12)

There are three ways a `PlayerInput` reaches a consumer. They are not interchangeable; picking the wrong one is a
correctness bug.

1. **`buildPlayerInput(step, componentId, localInputCache)` — the sim path.** Called once per simulation tick by the
   input provider the simulatable component registers (`OGBrawlerSimulatableComponent.cpp`), on the step's thread. It
   reads no member the game thread writes: it acquires the latest published sample (hence non-const) and calls og-brawler's
   `buildPlayerInput` with it. Do not add a read of the component's accessors or of the live input here. `localInputCache`
   is this character's own raw capture history, keyed by capture tick: og-sim's `SimulationInputResolution::collectInputAll`
   calls the provider before it pushes the tick's capture, so the line holds ticks up to the one before `step.getTick()`.
   It replaced a manager argument whose correction cache stored the applied input keyed by application tick, displaced
   by the input delay (`BrawlerMotionMatching.h`). Neutral input before the first publish and when unbound. This is the
   only input that is simulated and sent. Rate: the sim tick.
2. **`buildLatestVisualizationInput()` — the render echo.** A live sample of the continuous fields only, safe at render
   rate, from og-brawler's `buildLatestVisualizationInput` over `liveSample()`: the same continuous read as (1), packed
   with every discrete field neutral, and no motion matcher. Cosmetic only: never feed it to the simulation or to the
   input bundle. Rate: the render frame.
3. **`SimulationInputResolution::getLastRelayedInput` — the remote source.** The newest input relayed for a remote
   character, or nothing if none has arrived; nothing on the authority too, which keeps no relay store. Rate: the sim
   tick.

The local character's visualization reads (2) and remote proxies read (3) (og-brawler's
`BrawlerVisualizationInputSource.h`). (3) used to be CorrectionCache::getLatestInput; og-netcode-v2-input-relay T7
re-pointed the visualization to the relay store, T8 retired the server-to-client correction-input channel, and T16
deleted the cache's input column (m_inputBuffer, getInput, getLatestInput, pushPredictionInput), so the hazard of reading
a client's own prediction as authority is gone.

**The `[ClientPrediction]` line.** After a fed build, `buildPlayerInput` logs the component id, the tick, the left attack,
the triggered action and the movement flags byte, all read back from the packed input, so the line shows the wire fields
the sim consumes (movement-sim task 14: holding guard with no movement raises the flags' bit 0, and since
og-brawler-3rdControllerMode task 5 holding it while moving does not). It logs on `LogOGSimTick` at Verbose (its row in
og-sim's `UESimulationLogRoutes.h`), and `Config/DefaultEngine.ini` sets `LogOGSimTick=Warning`, so it is silent until
someone runs `Log LogOGSimTick Verbose`.

**The unit-aim check.** Outside Shipping, `checkUnitAim` `ensure`s that every aim this component hands out is unit
length: the staged last aim, `buildAimDirection`, and the aim of both builds. One function, so one `ensure` site.

## 5. The engine queries: camera forward and mouse aim

`refreshGameThreadCaches`, the body of `updateGameThreadCache` between the stamp and the staging:

* **The camera forward** is the player camera manager's rotation, or the follow camera's forward without a camera manager
  or without a player controller, converted to og-simulation axes. It is the view on screen, one frame old, which task
  48's camera director drives (`DAttackMachineSimulationRuntimeTweakables-rationale.md`, "Which camera forward").
* **No player controller:** a zero mouse aim, and return.
* **The cursor** is shown unless look mode is on (`SetShowMouseCursor`); in look mode the mouse aim is zero, and return.
* **The cursor latch:** the primary local player's cursor position goes to og-brawler's `noteCursor` (guard G-04).
* **The mouse aim:** the mouse is deprojected to a world ray, into two locals that start at zero, and og-brawler's
  `mouseAimFromCursorRay` takes the deprojection's result with the ray (guard G-05). When the deprojection fails (the
  viewport has no mouse position, for example while the cursor has never been over the window) the mouse aim is zero,
  so `stickRouting::aimDirection` falls back to the camera's flat forward unless a stick or a held aim decides it
  (og-brawler-bevy task 79, 2026-12-03; gate 18 found the unchecked call). Otherwise it calls `mouseAimOnGround`, which
  intersects the ray with the character's ground plane through the capsule centre, with the guard body's up (`UOGBrawlerSimulatableComponent::vizGround`)
  as the ground, or world up without a bound character. `UeAimFrame` keeps the arithmetic in Unreal axes and centimetres:
  `toAimPlaneVector` passes the engine's doubles unchanged, the plane normal is the ground's up converted to Unreal axes
  (`ueFrame::directionToUe`) or `FVector(0, 0, 1)`, and `aimOffsetToSim` converts the hit offset to og-simulation axes
  through `ueFrame` before the normalize, the order the statement used before the projection moved
  (normalize(directionToSim(offset))). A reject writes a zero aim.

## 6. The accessors

* **`getMoveStick`, `getAimStick`** return the logical sticks og-brawler's `routeRawSticks` gives for the live input and
  the loaded settings (which raw source feeds which logical stick, per scheme, is decided there and nowhere else).
  `getAimStick` feeds the solo camera (the character's `Tick`, through og-brawler's `soloCameraInput`); `getMoveStick` has
  no caller outside this component.
* **`buildAimDirection`, `buildMoveDirectionWorld`** — game thread only: they read the live input. `buildAimDirection` is
  always unit length (and checked, §4); `buildMoveDirectionWorld` is zero below the move deadzone, otherwise unit length
  (`dInput::stickRouting::cameraRelativeDirection` normalizes). The character's `Tick` and og-brawler's presentation
  (`BrawlerPresentation.h`) read `buildAimDirection`.
* **`getBlockLook`** is the look-mode toggle (the character's camera and the controls HUD read it). **`getHoldGuard`** is
  the raw guard button; the sim reads the resolved bit instead (og-brawler `BrawlerInputCollection-rationale.md` §7).
* **`consumeLookStick`** returns the mouse look summed since the last call and resets the sum.
* **`getInputDirectionInCameraSpace`** is `dInput::stickRouting::cameraRelativeDirection`.
* **The `static_assert`** pins `dInput::stickRouting::kMinMoveReferenceLength` to `KINDA_SMALL_NUMBER`, the value it
  replaced in the MoveRelativeAim reference test (og-brawler-swapped-aim-hold task 1).

## 7. The latency diagnostics

`getDiagnostics()` returns a view (og-simulation's `DiagnosticsConventions.md` §1) whose `inputSampledSeconds()` is the
stamp of the sample the latest `buildPlayerInput` consumed, or 0 before the first. `buildPlayerInput` stores it in
`m_consumedSampledSeconds` (an atomic, relaxed) on the step's thread, and the latency wrapper's
`BrawlerSessionGameUImpl::inputSampledSeconds` reads it right after, on the same thread. Diagnostic only, read by nothing
in production: the view, the atomic and the stamp's clock exist only while `OG_LATENCY_BUDGET_DIAGNOSTICS` is 1 (every
build but Shipping), so a production reader does not compile without it (OGSimulationUnreal's
`UELatencyBudgetDiagnostics-rationale.md` §3). It feeds no simulation input.
