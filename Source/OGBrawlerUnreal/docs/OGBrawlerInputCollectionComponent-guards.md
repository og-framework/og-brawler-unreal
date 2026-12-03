<!-- SPDX-License-Identifier: BUSL-1.1 -->
<!-- lint-external-ref: m_lastMoveInputWasGamepad -- the component's latch member until og-brawler-bevy task 17a moved it to og-brawler's BrawlerInputSample::lastMoveInputWasGamepad; quoted in G-01's shipped text -->
# `OGBrawlerInputCollectionComponent.h` and `.cpp` — guards

Prohibitions with a tagged site in `Source/OGBrawlerUnreal/OGBrawlerInputCollectionComponent.cpp`, from the conversion of
both files by og-brawler-bevy task 17a (2026-12-02). In the source a single line
`// ⛔G-nn  docs/OGBrawlerInputCollectionComponent-guards.md` sits directly above the statement where the forbidden edit
would be typed. Ids are opaque, stable, and retired rather than reused. The reasoning lives in
`OGBrawlerInputCollectionComponent-rationale.md`.

**If this file and the source disagree, the source is authoritative and this file is stale.**

The same task moved two prohibitions down with the code they guard, to og-brawler's `BrawlerInputCollection-guards.md`
(G-01, the continuous read; G-02, the neutral render echo). The one-producer rule of the sample mailbox is now an
`OG_CHECK` in og-brawler's `publishSample`, beside this component's `checkf`.

---

## G-01 — the D-pad query casts the owner to `APawn`

**Site:** `const APawn* ch = Cast<APawn>(GetOwner());` in `onMove`.

**Was, in source:**

> ⭐ [movement-sim task 19] `APawn` IS THE NARROWEST TYPE THAT ANSWERS THIS. The only
> thing wanted from the owner is its controller, and `GetController()` is `APawn`'s.
> ⛔ THIS IS NOT AN ACCESSOR SWAP. The previous cast named the engine's walking-pawn
> base, which this component's owner stopped deriving from in task 19, so it would
> return NULL on every event — `pc` null, the block below skipped, and
> `m_lastMoveInputWasGamepad` never written from this handler. The symptom is SILENT:
> a D-pad move would never latch gamepad and a WASD move would never clear a latch a
> stick set (the sticks latch in onMoveStick / onAim, which need no controller), and
> `buildAimDirection` and `buildMoveDirectionWorld` both gate the move-stick-feeds-aim
> fallback on that flag.

⛔ **Do not cast the owner to a narrower or different class here** (the engine's walking-pawn base, or
`AOGBrawlerUECharacter` "for consistency"). With a cast that fails, `pc` is null, the D-pad state is empty, and
og-brawler's `noteMoveKeys` leaves the latch alone: the latch member is now the collection's `lastMoveInputWasGamepad`.

**Consequence.** Silent: a D-pad move never latches the gamepad and a WASD move never clears a latch a stick set, and the
gamepad's move-stick-feeds-aim fallback (gated on the latch) misbehaves.

**Checked (2026-12-02).** `AOGBrawlerUECharacter` derives from `APawn` (`OGBrawlerUECharacter.h`); the component's
`onMove` passes the D-pad state as empty when there is no player controller.

**What breaks if the tag moves.** Nothing mechanical; no test drives Unreal's handlers.

---

## G-02 — the Aim action is bound on Completed too

**Site:** `ic->BindAction(AimAction, ETriggerEvent::Completed, this, &UOGBrawlerInputCollectionComponent::onAim);` in
`setupBindings`.

**Was, in source:**

> Completed too, so a released right stick reads exactly zero instead of keeping the
> last Triggered value (it is the move stick in AimRelativeSwapped).

⛔ **Do not delete this binding.** Without it the right stick keeps its last Triggered value after release.

**Consequence.** In AimRelativeSwapped the right stick is the move stick: the brawler keeps walking after the stick is
released. In the other schemes the aim stays where the stick last was.

**Checked (2026-12-02).** `dInput::stickRouting::routeSticks` routes the right stick to move in AimRelativeSwapped
(`StickRouting.h`). MoveStick, HoldGuard and both attacks are bound on Completed for the same reason.

**What breaks if the tag moves.** Nothing mechanical.

---

## G-03 — BlockLook is bound on Started only

**Site:** `ic->BindAction(BlockLookAction, ETriggerEvent::Started, this, &UOGBrawlerInputCollectionComponent::onBlockLook);`
in `setupBindings`.

**Was, in source:**

> BlockLook is a toggle (og-attackstatetransition-cleanup task 12): Started only, one edge per
> press, like the scheme switches below. A second binding for this action would flip twice.

⛔ **Do not bind BlockLook on another event, or a second time.** `onBlockLook` toggles; Triggered fires every frame the key
is held, and a second binding flips twice per press.

**Consequence.** Look mode flickers while the key is held, or a press leaves it unchanged.

**Checked (2026-12-02).** `onBlockLook` calls og-brawler's `toggleBlockLook`; og-brawler's `GameInputMapping.cpp` maps
BlockLook to 5 and the gamepad's top face button.

**What breaks if the tag moves.** Nothing mechanical.

---

## G-04 — only the primary local player's cursor feeds the latch

**Site:** `if (localPlayer != nullptr && localPlayer->IsPrimaryPlayer() && pc->GetMousePosition(cursorX, cursorY))` in
`refreshGameThreadCaches`.

**Was, in source:**

> Mouse movement clears the gamepad latch (og-attackstatetransition-cleanup task 13). The
> signal is the cursor position, not the Look action: with the cursor shown, the viewport
> releases mouse capture on every mouse-up, and the Look delta only flows under capture.
> Only the primary local player owns the mouse, so couch players on pads are not touched.
> Rule and threshold: dInput::stickRouting::lastInputWasGamepadAfterCursor (og-brawler
> DAttackMachineSimulationRuntimeTweakables-rationale.md §10).

⛔ **Do not drop the `IsPrimaryPlayer()` test, and do not feed the latch from the Look action instead of the cursor
position.** Every local player's controller reports the one mouse.

**Consequence.** A couch player on a pad loses the gamepad latch whenever the primary player moves the mouse; with the
Look action as the signal, the latch stops clearing once the viewport releases mouse capture.

**Checked (2026-12-02).** og-brawler's `noteCursor` applies `lastInputWasGamepadAfterCursor` (`kCursorLatchMinPixels`,
8 px); §10 of `DAttackMachineSimulationRuntimeTweakables-rationale.md` is "The gamepad latch". The table test's couch
frames (no primary cursor) keep the latch. The capture behaviour is task 13's finding, not re-read in the engine.

**What breaks if the tag moves.** Nothing mechanical.

---

## G-05 — the mouse aim takes the deprojection's result

**Site:** the `m_input.setMouseAim(brawlerInputCollection::mouseAimFromCursorRay<UeAimFrame>(cursorRayFound, ...))`
statement in `refreshGameThreadCaches`.

Added by og-brawler-bevy task 79 (2026-12-03); there was no comment in source before it.

⛔ **Do not drop `cursorRayFound` (pass `true`, or call og-brawler's `mouseAimOnGround` with the ray instead), and do
not leave `worldLocation` and `worldDirection` uninitialized.** When the player controller's
`DeprojectMousePositionToWorld` cannot read the mouse position it returns `false` and writes neither output.

**Consequence.** Without the result, a frame with no cursor over the viewport projects whatever the two locals held.
The mouse aim is packed into the `PlayerInput` and sent, so the brawler's attacks go in that direction. og-brawler-bevy's
gate 18 (UE-EQ2) saw it: on the packaged client an idle second local player, with the cursor parked off the window,
flipped between aiming sideways (about 90° from forward) and about straight back, 4 to 6 times a run.

**Checked (2026-12-03), in the engine's source.** The player controller's `DeprojectMousePositionToWorld` returns
`false` without a write when the game viewport client's `GetMousePosition` fails, which it does when no mouse is
attached or the viewport reports a negative mouse position; when the deprojection itself fails afterwards
(UGameplayStatics::DeprojectScreenToWorld), it zeroes both outputs. og-brawler-tests'
`BrawlerInputCollection.ACursorRayNotFoundGivesNoMouseAimAndTheCameraForwardAim` pins og-brawler's side: no ray gives a
zero aim, and the aim falls back to the camera's flat forward.

**What breaks if the tag moves.** Nothing mechanical. The test covers og-brawler's check, not this call.
