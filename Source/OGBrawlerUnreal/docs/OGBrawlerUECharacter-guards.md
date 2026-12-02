<!-- SPDX-License-Identifier: BUSL-1.1 -->
<!-- lint-external-ref: USimulatableNetSyncComponent -- deleted by og-input-latency task P5-8 (the net-sync component, the pawn's subobject, the bundle builder and the owner binding's net half); kept in the history -->
<!-- lint-external-ref: bindNetSync -- deleted by og-input-latency task P5-8 (the net-sync component, the pawn's subobject, the bundle builder and the owner binding's net half); kept in the history -->
<!-- lint-external-ref: FBodyInstance::UpdatePhysicalMaterials -- Unreal Engine body-instance method, outside every scan root -->
<!-- lint-external-ref: FBodyInstance::UpdateMassProperties -- Unreal Engine body-instance method, outside every scan root -->
<!-- lint-external-ref: GetSimplePhysicalMaterial -- Unreal Engine body-instance method, outside every scan root -->
<!-- lint-external-ref: GetComplexPhysicalMaterials -- Unreal Engine body-instance method, outside every scan root -->
<!-- lint-external-ref: ChaosPhysicsFactory -- deleted by og-session-runtime task 4 (OGSimulationUnreal's Chaos adapters, factory, tick mapper, time context, the Chaos engine traits and their two docs); kept in the history -->
# `OGBrawlerUECharacter.h` and `.cpp` — guards

Every prohibition that survived the task-25 conversion of the pawn's two files. Each entry has an
**opaque, stable id**. In the source, a single line `// ⛔G-nn  docs/OGBrawlerUECharacter-guards.md`
sits directly above the statement where the forbidden edit would be typed.

**If this file and the source disagree, the source is authoritative and this file is stale.**

⛔ **An id is never reused.** A guard that is deleted, or that becomes a compile-time or run-time
check, moves to §R and its number is spent forever.

⭐ The join is machine-checked in both directions by this repository's guard-tag lint. ⚠ It checks
that an entry EXISTS, never that its text is TRUE.

Orientation, provenance, history and the corrections found before the move live in
`OGBrawlerUECharacter-rationale.md`. Text in `>` blocks is the shipped bytes of the comment the
entry replaced.

---

## G-01 — the capsule is 42 / 96 because the movement descriptor says so; never change one side alone

**Site:** `GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);` in the constructor.

> ⛔⛔ 42 / 96 IS A CONTRACT. `brawlerMovementSimulation::PhysicsSetup::body` ships
> `CapsuleGeometry{0.42f, 0.96f}` [metres since og-sim-metres-yup; the comment gave the centimetre values 42 and 96] with `isRoot`, and `ChaosPhysicsFactory`'s adopt-root branch
> `checkf`s the authored capsule AGAINST the descriptor instead of resizing it — a different
> number here asserts at the first character registration.

> ⛔⛔ 42 / 96 IS A CONTRACT, NOT A TUNING VALUE. […] A different size in the constructor is an
> immediate assert at the first character registration. Change both together or neither.

**Consequence.** A size that disagrees fails a `checkf` at the first registration (radius and
half-height compared with `FMath::IsNearlyEqual`): the check in `tryRegister`'s first-call bind (the
session's since og-ue-simulationcomponentandmanagersplit task 28; og-simulationscheduler-withjolt task 53,
design D14), which is `BrawlerJoltBindingUImpl::checkCapsuleContract`, called first in the Jolt host's
`createBodies_GameThread`, since og-tickdriver task 15a. Jolt builds the character body from the
descriptor, so nothing would fail by itself; but this capsule stays the mouse-aim plane and the
camera anchor, so a size that disagrees makes aim and view disagree with the simulated body.

The former Chaos configuration (removed by og-session-runtime tasks 3–6) had a second check, the one
the quote names: the Chaos factory's adopt-root branch, which adopted this capsule as the root body.

**Units (og-sim-metres-yup tasks 5a, 7, 8, 7b and 22).** 42 / 96 are UE centimetres. The descriptor ships
`CapsuleGeometry{0.42f, 0.96f}` (`BrawlerMovementSimulation.h`), in og-simulation metres, and both checks convert the
descriptor's sizes to UE units with `ueFrame::lengthToUe` before they compare. So the contract is 42 / 96 cm on this
side and 0.42 / 0.96 m on the simulation's: change both together.

⚠ The `checkf` compiles out when `DO_CHECK == 0`, and a Shipping build would then run with a
capsule whose size disagrees with the simulation's.

**What breaks if the tag moves.** The mirror is also quoted by line in `SimulatableBrawlerTypes.h`
and `BrawlerMovementSimulation-rationale.md`. Neither is checked.

---

## G-02 — the capsule subobject keeps the engine's old name, `CollisionCylinder`

**Site:** `CapsuleComponent = CreateDefaultSubobject<UCapsuleComponent>(TEXT("CollisionCylinder"));`.

> ⛔ THE SUBOBJECT NAME IS DELIBERATELY THE ENGINE'S OLD ONE. `[PhysicsFactory.AdoptRoot]`
> logs the adopted component's NAME, and every PIE transcript on this initiative (task 15
> §GATE 1 onwards) records `CollisionCylinder`. Keeping it makes "PIE parity with task 15"
> a line-for-line comparison instead of a judgement call.

**Consequence.** A rename compiles and runs. It renames a default subobject that serialized instances
refer to by name. The Jolt configuration adopts nothing, so it prints no `[PhysicsFactory.AdoptRoot]`
line (og-simulationscheduler-withjolt task 19). In the former Chaos configuration (removed by
og-session-runtime tasks 3–6) a rename also broke the line-for-line comparison of those lines against
the recorded transcripts, because the Chaos factory's adopt-root branch logged the adopted component's
name; no code emits that line since.

---

## G-03 — the engine's stock movement component is gone; do not re-introduce a second authority over the capsule

**Site:** an absence tag in the constructor, after the three `bUseControllerRotation*` writes,
where a movement component would be created.

> ⛔⛔ THE ENGINE'S STOCK MOVEMENT COMPONENT IS GONE — not disabled, DELETED WITH THE BASE
> CLASS. Locomotion is `brawlerMovementSimulation`; do not re-introduce a second authority
> over this capsule.

**Consequence.** The capsule has exactly one writer, and a second writer (a movement component, or
re-basing the class on the engine's walking-pawn base) fights it:

* **Jolt configuration** (og-simulationscheduler-withjolt task 19): the character's body is a Jolt
  slot body built from the movement descriptor, and this capsule does not simulate
  (`tryRegister`'s Ready path, `TickDriverBackendUImpl::onRegistered_GameThread`, switches its physics simulation
  off). The render sync, og-simulation's presenter through `UERenderTargetTable::applyRootPose`, is the only
  writer: once per frame at the
  end of physics it teleports the capsule to the interpolated render pose. A second writer moves the
  capsule between two applies, and the capsule is the mouse-aim plane point and the camera anchor, so
  the aim fed into the next simulated tick is measured from the wrong point. In a development build
  the render apply's held check logs a `[SimHost.RenderApply]` MOVED Warning the first time it
  happens.

In the former Chaos configuration (removed by og-session-runtime tasks 3–6) the physics factory
adopted and simulated the capsule, the movement sub-simulation wrote it every tick (`drivesBody`), and
the engine's end-of-physics sync moved it to the interpolated result.

---

## G-05 — actor-movement replication stays OFF

**Site:** `this->SetReplicateMovement(false);` in the constructor.

> [movement-sim task 15] ⛔ ACTOR MOVEMENT REPLICATION OFF (R6). The capsule's pose is
> carried by the simulation's own state wire and reproduced on every peer by
> `brawlerMovementSimulation::integrate` step 5, then corrected through the resim path.
> Leaving UE's actor-movement replication on would put a SECOND, unsynchronised copy of
> the same pose on the wire and fight the correction with visible rubber-banding.

---

## G-06 — `kRideHeightMirror` mirrors `m_movementStaticData.rideHeight`; change both together

**Site:** `static constexpr float kRideHeightMirror = 10.f;` in the constructor.

> ⚠ THE 10.f MIRRORS `m_movementStaticData.rideHeight` (`SimulatableBrawlerTypes.h`, the
> one place it is authored) exactly as the 42/96 capsule dimensions mirror
> `InitCapsuleSize` above — the sub-simulation is engine-free and cannot read this file,
> so the pairing is maintained by hand. CHANGE BOTH TOGETHER or the character walks with
> its feet 10 cm into, or 10 cm above, the floor.

**What breaks if the tag moves.** Nothing checks the pair. `rideHeight` is a constructor argument
of a runtime-built `StaticData`, so a `static_assert` cannot reach it.

---

## G-07 — `RebuildHumanoidMesh` ends by re-applying the brawler tint; never drop the call

**Site:** `ApplyBrawlerColor();` at the end of `RebuildHumanoidMesh`.

> ⛔ MUST BE LAST. Every createSection above sets the BASE material, so a rebuild
> silently reverts the brawler tint. This re-applies it. Do not move this above
> the sections, and do not drop it when adding a fourth section.

**Consequence.** Without it every rebuild leaves the mesh in the base material, and the tint the
scoreboard's swatch column matches is gone from the world. The **ordering** half ("do not move
this above the sections") is an ordering prohibition a tag cannot stop; it is kept, untagged, in
the rationale §4.

---

## G-09 — `RingoutScore` replicates with a plain `DOREPLIFETIME`, never `COND_OwnerOnly`

**Site:** `DOREPLIFETIME(AOGBrawlerUECharacter, RingoutScore);`.

> ⛔⛔ [ringout task 5] NOT COND_OwnerOnly EITHER, AND HERE IT IS LOAD-BEARING RATHER
> THAN MERELY CORRECT. A scoreboard shows EVERYONE's score to EVERYONE: a viewer needs
> the other three rows far more than their own, which they could have read locally.

**Consequence.** Under `COND_OwnerOnly` every row for another machine's brawlers freezes at its
last value (0 for a brawler that joined after). ⚠ The shipped block also claimed it would starve
split-screen siblings on the SAME machine; that is false (rationale §6.2, C-4). A split-screen
player's child connection counts as its parent's owner.

---

## G-10 — `SimCharacterIdValue` replicates with a plain `DOREPLIFETIME`: never `COND_OwnerOnly`, never `COND_InitialOnly`

**Site:** `DOREPLIFETIME(AOGBrawlerUECharacter, SimCharacterIdValue);`.

**Prohibition (task 25, new).** Keep the plain form.
* `COND_OwnerOnly`: a client registers every remote proxy under that proxy's replicated id, so
  it needs every character's id, not just its own. Under `COND_OwnerOnly` a proxy's id never
  arrives, and its registration waits at `SimCharacterId::None` until the component's
  600-attempt `checkf` fires.
* `COND_InitialOnly`: the authority assigns the id in
  `UOGBrawlerSimulatableComponent::resolveRegistrationKey` (a registration hook the binding's `tryRegisterWithNewFramework`
  calls, since og-ue-simulationcomponentandmanagersplit task 29), one or more frames after the
  component's `BeginPlay`. That is normally after the pawn's first bunch, so the initial-only
  send carries 0 and the id is never sent. Every client then waits until the same `checkf`.

**What breaks if the tag moves.** Nothing mechanical checks the condition, and the LLT target
cannot reach replication. The failure shows only in a networked PIE run, as a client stuck
`Pending`.

---

## G-11 — `OnRep_RingoutScore`'s log line prints the SIMULATION id, never the pawn's

**Site:** the `OGBLOG_G("[Warning][Ringout.score.client] id=%u score=%d", …)` statement.

> ⛔ THE SIM ID, NOT THE PAWN'S. See GetSimCharacterId() - every other `id=%u` in the
> simulation's logs is the SimmableUpdateComponent's, so printing the pawn's would make
> this line unjoinable with the [Ringout.death] and [Ringout.spawnSlot] lines beside it.

**Correction (task 25).** "The SimmableUpdateComponent's" is now "the peer-stable
`SimCharacterId`", and the argument is `toStorageKey(GetSimCharacterId())`.

**Why a tag and not the type.** `%u` also accepts `AActor::GetUniqueID()`'s `uint32`, so
substituting the pawn's id here still compiles.

---

## G-12 — `SetAuthoritativeRingoutScore` does not self-call `OnRep_RingoutScore`

**Site:** an absence tag at the end of `SetAuthoritativeRingoutScore`.

> ⚠ NO `OnRep_RingoutScore()` CALL HERE, and the asymmetry with `PossessedBy`'s
> `ApplyBrawlerColor()` is deliberate. That one self-calls because the listen-server
> host's own pawn gets no OnRep and the tint would otherwise never be APPLIED. Nothing
> is applied here — the scoreboard reads the property directly — so a self-call would
> only duplicate the diagnostic line on the host and make the log lie about which side
> received what.

**Correction (og-input-latency P7-4).** The tint's self-call is no longer in `PossessedBy`: it is the
last statement of `SetAuthoritativeSimCharacterId` (G-22), for the same reason. The prohibition here is
unchanged.

---

## G-13 — the material parameter is named `Color`, once, at this write site

**Site:** `HumanoidColorMID->SetVectorParameterValue(TEXT("Color"), GetBrawlerColor());` in
`ApplyBrawlerColor` (the value was the `BrawlerColor` member until og-input-latency P7-4).

> `Color` is BasicShapeMaterial's vector parameter. A wrong name here fails
> SILENTLY — the mesh renders in the base tint and nothing logs — so it is
> named once, at this single write site, rather than being spread around.

---

## G-16 — `SetupPlayerInputComponent` re-adds the input mapping context after initializing the translator

**Site:** the `InputCollection->addInputMappingContextForController(Controller);` statement in
`SetupPlayerInputComponent`.

> CRITICAL: for client-side mid-game-spawned pawns (LP1+ via CreatePlayer),
> the IMC-add calls in OnRep_Controller / PossessedBy / BeginPlay all fire
> BEFORE this initialize() because client-side possession/replication order
> is different from LP0's game-start order. Those earlier addToSubsystem
> calls are silent no-ops because m_inputTranslator's mapping context is
> still null. We re-add here so the joining LP's Enhanced Input subsystem
> actually receives the IMC and can match incoming gamepad events.

**Consequence.** Deleting it leaves a mid-game-joined local player with no mapping context and
no input. Nothing logs: `InputMappingUETranslator::addToSubsystem` returns silently on a null
context.

---

## G-17 — the capsule's phys-material override is applied in `PostInitializeComponents`, never in the constructor

**Site:** an absence tag in the constructor, directly after `CapsulePhysicalMaterial->Restitution = 0.f;`,
where the `SetPhysMaterialOverride` call used to be and where it would be typed back.
The call itself is the first statement after `Super::PostInitializeComponents();`.

New guard (og-brawler-shrink-install task 9, 2026-09-26). It replaced no comment, so it has no `>`
block.

⛔ **DO NOT MOVE `GetCapsuleComponent()->SetPhysMaterialOverride(CapsulePhysicalMaterial);` BACK INTO
THE CONSTRUCTOR**, and do not call anything else there that reaches
`FBodyInstance::UpdatePhysicalMaterials` or `FBodyInstance::UpdateMassProperties`. The native class
default object is constructed when the module loads, before `GEngine` exists, and both functions
read `GEngine->DefaultPhysMaterial`.

**Consequence.** Every process that loads this module logs three `LogPhysics: Error` lines from the
class default object (`GetSimplePhysicalMaterial` twice, `GetComplexPhysicalMaterials` once). That
includes the editor, `-game` and the cook commandlet. The cook counts them as errors, so **every
package of the project fails** (`Error_UnknownCookFailure`, UAT exit code 25).

⛔ **Wrapping the constructor call in `if (!HasAnyFlags(RF_ClassDefaultObject))` is NOT the
equivalent fix**, even though the engine's error text suggests it. That wrap leaves the override
`None` on every class default object. A pawn whose archetype is a Blueprint then gets its capsule's
properties re-copied from that archetype after the constructor has run, so it loses the override.
The derivation is in the rationale §2.

**What breaks if the tag moves.** Nothing mechanical. The engine's `LogPhysics: Error` at startup
and the failing cook are the only detectors, and the cook is the one that fails loudly.

---

## G-23 — the solo camera's raw inputs go to `soloCameraInput` as read: no frame time, no normalize, no negation

**Site:** the `const dAttackCameraBehaviour::OrbitCameraInput input = brawlerCameraDirector::soloCameraInput(...)`
statement in `Tick`.

New guard (og-brawler-bevy task 48, 2026-12-02), the Unreal half of G-19 after the input assembly moved to og-brawler.

⛔ **PASS `consumeLookStick()` AND `getAimStick()` UNCHANGED. Do not multiply the mouse value by `DeltaSeconds`,
normalize or threshold it, and do not negate the aim stick's Y here.**

**The consequence.** og-brawler's `soloCameraInput` does both conversions: it takes the mouse sum as a displacement and
negates the stick's Y (og-brawler `BrawlerCameraDirector-guards.md` G-01, which is G-19's text). A frame time or a dead
zone here brings back what G-19 removed; a minus here cancels the director's, so stick up looks down. No error and no
log.

**What breaks if the tag moves.** `PresentationReplay.TheRecordingsInTheReplayDirReplayAtZeroUlp` records the
`lookUnits` and `aimStick` variables and the input this statement built, and replays the recorded variables through
`soloCameraInput`. An edit inside the `SoloLookControls{…}` argument (a frame time, a minus) makes the built input differ
from the replayed one, so the replay fails. An edit where `lookUnits` or `aimStick` is assigned changes the recorded
value as well, so a recording made after it still replays at 0 ulp; only PIE shows the camera turning wrongly.

---

## G-22 — `SetAuthoritativeSimCharacterId` applies the tint itself: the authority's pawn gets no OnRep

**Site:** `ApplyBrawlerColor();`, the last statement of `SetAuthoritativeSimCharacterId`.

**Moved from** G-15 (og-input-latency P7-4, 2026-11-12), with its reason. The colour is derived from
the sim id since that task (rationale §5), so it is applied where the id is written, not in
`PossessedBy`. G-15's text, the shipped comment:

> The listen-server's own pawn gets no OnRep, so apply here too.

**Prohibition.** Keep the call. A client tints a brawler in `OnRep_SimCharacterIdValue`, when the id
replicates in. The authority writes `SimCharacterIdValue` here, and the engine runs no RepNotify for a
C++ write on the authority, so this call is the only one that tints the authority's pawns once their
id exists.

**Consequence.** Without it, on a listen server or in standalone, every brawler renders in white on
the authority. `RebuildHumanoidMesh`'s call (G-07) runs in `PostInitializeComponents`, before the id
is assigned, when `GetBrawlerColor()` still returns `FLinearColor::White`. The scoreboard is not
affected: it calls `GetBrawlerColor()` when it draws, so its swatch shows the palette colour while
the mesh beside it stays white.

**What breaks if the tag moves.** Nothing mechanical. The low-level test targets do not link this
module, and a dedicated server renders nothing. Only a rendered run on a listen server or in
standalone shows it.

---

## §R — Retired ids

⛔ **Spent forever.** This number may not appear as a `⛔G-nn` tag again.

### G-19 — RETIRED (og-brawler-bevy task 48, 2026-12-02): moved to og-brawler's `BrawlerCameraDirector-guards.md` G-01

**Was:** *the orbit camera's input: the mouse sum goes in as-is, and the aim stick's Y is negated*. The site was the
`const dAttackCameraBehaviour::OrbitCameraInput input{ ... }` statement in `Tick`.

**Why it retired.** The input assembly moved to og-brawler's `brawlerCameraDirector::soloCameraInput`, with G-19's text
as that file's G-01. What stays here, passing the raw values unchanged, is G-23.

### G-04 — RETIRED (og-session-runtime task 7b, 2026-11-23): its premise was removed

**Was:** *the capsule's restitution stays 0*.

**Why it retired.** Successor: none: premise removed by og-session-runtime tasks 3–6. The prohibition kept a rebound out
of step 6' in the former Chaos configuration, where the physics factory simulated this capsule, and tasks 3–6 removed
that configuration. Nothing simulates the capsule now: no code calls `SetSimulatePhysics` on it, and the Jolt character
body takes friction 0 and restitution 0 from `JoltBodyDefaults.h`'s `kAdoptedRootMaterial`, which
`JoltPhysicsFactory.cpp` gives every root body, never from this material. A restitution above 0 here changes nothing
simulated. The constructor still writes 0 (rationale §2).

**The entry as it stood:**

**Site:** `CapsulePhysicalMaterial->Restitution = 0.f;` in the constructor.

> RESTITUTION 0 IS LOAD-BEARING (revision 6): step 6' measures the solver's positional
> push-out and adopts it, so a bouncy capsule would feed a rebound back into the movement
> state.

**Consequence.** In the former Chaos configuration (removed by og-session-runtime tasks 3–6), where
the physics factory simulated this capsule, any restitution above 0 turned contacts into a rebound
that step 6' adopted as movement. Since then the material is inert for gameplay: the capsule never
simulates, and the Jolt character body takes friction 0 and restitution 0 from `JoltBodyDefaults.h`'s
`kAdoptedRootMaterial` (`OGBrawlerUECharacter-rationale.md` §2). A restitution above 0 here changes
nothing simulated; it would matter again only if this capsule simulated. Friction 0 is recorded in
the rationale but is not relied on, so it has no guard.

### G-20 — RETIRED (og-input-latency P5-8, 2026-11-18): the property it guarded was deleted

**Was:** *`PhysicsSlotValue` replicates with a plain `DOREPLIFETIME`: never `COND_OwnerOnly`, never `COND_InitialOnly`*.

**Why it retired.** Task P5-8 deleted `PhysicsSlotValue`, its accessors and its registration. Since task P5-7 the slot
the authority chose reaches every client on that character's og-sim-net roster entry, which og-sim-net's server sends to
every attached connection, and in its snapshot to a connection that attaches later, so no condition on an engine property
can starve a client of it (rationale §9.1).

**The entry as it stood:**

**Site:** `DOREPLIFETIME(AOGBrawlerUECharacter, PhysicsSlotValue);`.

**Prohibition (og-simulationscheduler-withjolt task 66, new).** Keep the plain form, for the same two
reasons as G-10.
* `COND_OwnerOnly`: a client binds every character's Jolt bodies, remote proxies included, and binds each
  one in the slot the authority chose for it, so it needs every character's slot, not just its own. Under
  `COND_OwnerOnly` a proxy's slot never arrives, and the client's acquire waits
  (`[SimHost.Slot] wait=WaitForReplication`) until the component's 600-attempt `checkf` fires.
* `COND_InitialOnly`: the authority writes the slot in `UOGBrawlerSimulatableComponent::initializeWithManager` (a registration
  hook the binding's `tryInitializeWithManager` calls, since og-ue-simulationcomponentandmanagersplit task 29)
  (through `UESimulationSession::registerVizVolume`, the manager's until og-ue-simulationcomponentandmanagersplit task 24b), one or more frames after the component's
  `BeginPlay`. That can be after the pawn's first bunch, so the initial-only send would carry 0 and the
  slot would never be sent.

**What breaks if the tag moves.** Nothing mechanical checks the condition, and the LLT targets cannot
reach replication. The failure shows only in a networked run, as a client stuck waiting for a slot.

### G-21 — RETIRED (og-input-latency P5-8, 2026-11-18): the statement it guarded was deleted

**Was:** *the NetSync bind stays in `PostInitializeComponents`, never in a `BeginPlay`*.

**Why it retired.** Task P5-8 deleted the sibling component, its subobject on this pawn and the bind. Nothing on the pawn
receives a replication notification before `BeginPlay` that needs a bound component any more (rationale §15).

**The entry as it stood:**

**Site:** `BrawlerSimulatable->bindNetSync(*SimulatableNetSync);`, the last statement of `PostInitializeComponents`.

New guard (og-ue-simulationcomponentandmanagersplit task 20a, 2026-10-21). It replaced no comment, so it has no `>`
block.

⛔ **DO NOT MOVE THE BIND INTO `BeginPlay`** — the character's or either component's — and do not defer it to a timer.
On an Iris client a replicated character is spawned with `PostInitializeComponents` run and `BeginPlay` held back, and
the initial state's notifications fire in between, so a character that arrives with a written correction buffer — every
existing character, for a client that joins or rejoins a running session — gets its first `OnRep_CorrectionState`
before any `BeginPlay`. Unbound, `USimulatableNetSyncComponent` stops on its `checkf` ("no binding attached").

**Seen failing (task 20a).** With the bind moved into `UOGBrawlerSimulatableComponent::BeginPlay`, a harness session's first
client hit that `checkf` at its first join; with the move applied to the rejoining process only, the rejoining client hit
it on an existing character, 5 s after it started. Rationale §15.

### G-08 — RETIRED (og-input-latency P7-4, 2026-11-12): the property it guarded was deleted

**Was:** *`BrawlerColor` replicates with a plain `DOREPLIFETIME`, never `COND_OwnerOnly`*. The site
was `DOREPLIFETIME(AOGBrawlerUECharacter, BrawlerColor);`, and the shipped comment read:

> ⛔ NOT COND_OwnerOnly — every client must see every brawler's colour.

**Why it retired.** The `BrawlerColor` property, its `OnRep_BrawlerColor` and its registration are
gone. Every peer derives the colour from the sim id through `GetBrawlerColor()` (rationale §5). The
fact it protected, that every client needs every brawler's colour, now rests on
`SimCharacterIdValue`'s plain `DOREPLIFETIME`, which G-10 already guards: under `COND_OwnerOnly` a
proxy's id, and so its colour, would never arrive.

### G-14 — RETIRED (og-input-latency P7-4, 2026-11-12): the counter was deleted

**Was:** *the colour counter advances on the authority only*. The site was `if (HasAuthority())` in
`PossessedBy`, and the shipped comments read:

> ⛔ SERVER-ONLY. Never read or written on a client — a client's count would
> diverge from the authority's and hand two brawlers the same tint.

> Authority only: PossessedBy does not run on clients, but HasAuthority() is
> stated rather than assumed because the counter must never advance twice.

**Why it retired.** The file-scope counter `gNextBrawlerColorIndex` and the branch are gone, and
nothing counts any more. `vizPalette::tintIndexFor` (this file's paletteIndexFor until og-brawler-bevy task 33)
is a pure function of the sim id, with `static_assert`s on
ids 1, 10 and 11. The id itself is allocated once, on the authority (`SimCharacterId-guards.md`
G-01). A client cannot diverge from the authority, because both compute from the same replicated
byte.

### G-15 — RETIRED (og-input-latency P7-4, 2026-11-12): moved to G-22

**Was:** *`PossessedBy` applies the tint itself: the listen-server host's pawn gets no OnRep*. The
site was `ApplyBrawlerColor();` inside `PossessedBy`'s `HasAuthority()` branch.

**Why it retired.** The colour is known once the id is written, not at possession, so the self-apply
moved to the end of `SetAuthoritativeSimCharacterId`, with its reason. **Successor:** G-22.

### G-18 — RETIRED (og-attackstatetransition-cleanup task 9, 2026-10-04): the mirrored length was deleted

**Was:** *the seed's boom length mirrors the camera behaviour's full boom length; change both together*
(task 7). The seed wrote a function-local 900 that had to equal the length the old camera's integrate
computed at the target pitch.

**Why it retired.** No copy is left to drift. The seed no longer writes a length: `seedCameraBoomAtIsoRotation`
calls `applyCameraStateToBoom`, which writes `dAttackCameraBehaviour::boomLength` on the seed frame and on
every `Tick` after it, and the constructor's default length is `dAttackCameraBehaviour::kBoomLengthAtTargetPitch`.
The length curve has one definition, in og-brawler `DAttackCamera.h`.

