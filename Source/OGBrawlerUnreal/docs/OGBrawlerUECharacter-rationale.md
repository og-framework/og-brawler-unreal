<!-- SPDX-License-Identifier: BUSL-1.1 -->
<!-- lint-external-ref: ISimulatableOwnerBinding -- deleted by og-input-latency task P5-8 (the net-sync component, the pawn's subobject, the bundle builder and the owner binding's net half); kept in the history -->
<!-- lint-external-ref: SimulatableNetSync -- deleted by og-input-latency task P5-8 (the net-sync component, the pawn's subobject, the bundle builder and the owner binding's net half); kept in the history -->
<!-- lint-external-ref: SimulatableNetSyncComponent-rationale.md -- deleted by og-input-latency task P5-8 (the net-sync component, the pawn's subobject, the bundle builder and the owner binding's net half); kept in the history -->
<!-- lint-external-ref: USimulatableNetSyncComponent -- deleted by og-input-latency task P5-8 (the net-sync component, the pawn's subobject, the bundle builder and the owner binding's net half); kept in the history -->
<!-- lint-external-ref: bindNetSync -- deleted by og-input-latency task P5-8 (the net-sync component, the pawn's subobject, the bundle builder and the owner binding's net half); kept in the history -->
<!-- lint-external-ref: ASimulationManagerUImpl -- RENAMED by og-ue-simulationcomponentandmanagersplit task 30 to AOGBrawlerSimulationManager; kept in the verbatim carried comments of §7 -->
<!-- lint-external-ref: ASimulationManagerUImpl::OnPostPhysicsStep -- RENAMED by og-ue-simulationcomponentandmanagersplit task 30 to AOGBrawlerSimulationManager (the post-physics pass is UESimulationSession::onPostPhysicsStep since task 27a); kept in the verbatim carried comments of §7 -->
<!-- lint-external-ref: ASimulationManagerUImpl::BeginPlay -- RENAMED by og-ue-simulationcomponentandmanagersplit task 30 to AOGBrawlerSimulationManager::BeginPlay; kept in the verbatim carried comments of §8 -->
<!-- lint-external-ref: Character.cpp -- the engine's walking-pawn source file, read through the GitHub API; the engine is not vendored into this repository -->
<!-- lint-external-ref: impl_notes_ringout_5.md -- a private workspace document of the brawler-ringout-gamemode initiative, quoted verbatim; not in this repository -->
<!-- lint-external-ref: UActorChannel::ReplicateActor -- Unreal Engine method, outside every scan root -->
<!-- lint-external-ref: DataChannel.cpp -- Unreal Engine source file, outside every scan root -->
<!-- lint-external-ref: bIsPushBased -- Unreal Engine lifetime-property flag; named because this module does NOT use it -->
<!-- lint-external-ref: InputCollection::onMove -- quoted verbatim: the pawn's member InputCollection, whose class is UOGBrawlerInputCollectionComponent; the real member is UOGBrawlerInputCollectionComponent::onMove -->
<!-- lint-external-ref: SkeletalMeshComponent -- quoted verbatim as an ABSENCE claim: no such component exists in this module -->
<!-- lint-external-ref: AnimInstance -- quoted verbatim as an ABSENCE claim: no such class is used in this module -->
<!-- lint-external-ref: m_weaponVis -- deleted commented-out code, recorded as history; it must NOT resolve -->
<!-- lint-external-ref: PhysicsTick -- removed by og-simulationscheduler-withjolt task 19 (a dead physics member), recorded as history; it must NOT resolve -->
<!-- lint-external-ref: OnCalculateCustomPhysics -- removed by og-simulationscheduler-withjolt task 19 (a dead physics member), recorded as history; it must NOT resolve -->
<!-- lint-external-ref: CustomPhysics -- removed by og-simulationscheduler-withjolt task 19 (a dead physics member), recorded as history; it must NOT resolve -->
<!-- lint-external-ref: m_weaponConstraint -- removed by og-simulationscheduler-withjolt task 19 (a dead physics member), recorded as history; it must NOT resolve -->
<!-- lint-external-ref: AddCustomPhysics -- Unreal Engine body-instance method; named because this module never calls it -->
<!-- lint-external-ref: UpdatePhysicalMaterials -- Unreal Engine body-instance method, outside every scan root -->
<!-- lint-external-ref: UpdateMassProperties -- Unreal Engine body-instance method, outside every scan root -->
<!-- lint-external-ref: GetSimplePhysicalMaterial -- Unreal Engine body-instance method, outside every scan root -->
<!-- lint-external-ref: GetComplexPhysicalMaterials -- Unreal Engine body-instance method, outside every scan root -->
<!-- lint-external-ref: FObjectInitializer::CreateDefaultSubobject -- Unreal Engine method, outside every scan root -->
<!-- lint-external-ref: CoreUObject/Private/UObject/UObjectGlobals.cpp -- Unreal Engine source file, outside every scan root -->
<!-- lint-external-ref: ComponentInits -- Unreal Engine FObjectInitializer member, outside every scan root -->
<!-- lint-external-ref: InitSubobjectProperties -- Unreal Engine FObjectInitializer method, outside every scan root -->
<!-- lint-external-ref: USimmableUpdateComponent -- RENAMED by og-ue-simulationcomponentandmanagersplit task 21a to UOGBrawlerSimulatableComponent (the property is BrawlerSimulatable since then, ruling R-1); kept in the verbatim quote of §9 -->
<!-- lint-external-ref: ChaosPhysicsFactory::applyDescriptor -- deleted by og-session-runtime task 4 (OGSimulationUnreal's Chaos adapters, factory, tick mapper, time context, the Chaos engine traits and their two docs); kept in the history -->
<!-- lint-external-ref: Source/OGSimulationUnreal/ChaosPhysicsFactory.cpp -- deleted by og-session-runtime task 4 (OGSimulationUnreal's Chaos adapters, factory, tick mapper, time context, the Chaos engine traits and their two docs); kept in the history -->
# `AOGBrawlerUECharacter` — rationale

Companion to `Source/OGBrawlerUnreal/OGBrawlerUECharacter.h` and
`Source/OGBrawlerUnreal/OGBrawlerUECharacter.cpp`. The source files carry the code and one-line
guard tags; the prohibitions are in `OGBrawlerUECharacter-guards.md`, and everything else that
used to be a comment in those two files is here. Text quoted in `>` blocks is the shipped bytes
of the comment it replaced; where a quoted claim was found false before the move (R0), the
correction sits directly under the quote and in §13.

Related documents, which remain authoritative for their own subjects:
`ScoreboardDisplay-rationale.md` (how the scoreboard joins this pawn's replicated score and tint
to simulation state), `OGBrawlerSimulatableComponent-rationale.md` (registration),
`OGBrawlerSimulationManager-rationale.md` (the score push and the id allocator's owner).

---

## 1. The root collision capsule — created and owned by this class

> [movement-sim task 19] ⭐ THE ROOT COLLISION CAPSULE — CREATED AND OWNED BY THIS CLASS.
> Until this task the pawn derived from the engine's stock walking-pawn base, which created
> this component, named it, made it the root, and handed its movement component the very
> same component to drive. That movement component was retired in task 15 — the movement
> sub-simulation owns locomotion — so the base class was doing exactly ONE useful thing for
> us: a handful of constructor lines. They live in our own constructor now, and the base is
> `APawn`.

> [movement-sim task 19] ⭐ THE ROOT CAPSULE, CREATED HERE. These are the lines the engine's
> stock walking-pawn base used to run for us — read off `Character.cpp`'s constructor at
> `ref=5.6` through the GitHub API (the local engine tree is out of bounds on this
> initiative), kept in the same order, and given this project's capsule size. Nothing else
> that base class provided was still in use by the time this task ran, so the whole of the
> inheritance is replaced by what you can read below.

The 42 / 96 contract, the subobject name, and the removed stock movement component are guards
G-01, G-02 and G-03.

> ⚠ THE FOUR SETTINGS AFTER THE SIZE ARE CARRIED OVER FOR BEHAVIOUR NEUTRALITY, not because
> anything in this project reads them today: the collision profile is what the capsule
> answers with between spawn and registration (`ChaosPhysicsFactory::applyDescriptor` then
> sets object type, responses, simulate-physics and gravity from the descriptor and owns it
> from that point on), `SetShouldUpdatePhysicsVolume` keeps physics-volume tracking on, and
> the two navigation/step-up bits are inert with no other stock-movement pawn in the game.
> They are kept so this migration moves nothing observable; drop them in a task that says so.

Verified 2026-09-26: `ChaosPhysicsFactory::applyDescriptor` sets simulate-physics, gravity and the
collision object type from the descriptor (`Source/OGSimulationUnreal/ChaosPhysicsFactory.cpp`).
That factory and the Chaos configuration it served were removed by og-session-runtime tasks 3–6 (§1.2).
The block counts "four settings" and then lists five calls after the size (profile, step-up,
physics volume, affect-navigation, dynamic obstacle); the reasoning covers all five.

`GetCapsuleComponent()`:

> Returns the root collision capsule.
> ⭐ DELIBERATELY THE SAME NAME the engine base class used to provide, so all seven
> pre-existing call sites across three files are unchanged by the migration. This is also the
> component the movement sub-simulation ADOPTS as its body (`PhysicsSetup::body.isRoot`),
> which is why its authored size is a contract rather than a tuning value — see the
> capsule member above.

"Seven call sites across three files" is a count at migration time; on 2026-09-26 the tree has
14 `GetCapsuleComponent()` calls in four files, 11 of them in this pawn's own two files.

### 1.1 The stock movement component, and what keeps the capsule single-authority

> [movement-sim task 15] Every tuning knob that used to live on it (JumpZVelocity,
> AirControl, the walk-speed cap, the analog-walk floor, the braking decelerations) is now
> authored ONCE in `simulatableBrawler::StaticData::m_movementStaticData`
> (`OGBrawler/SimulatableBrawlerTypes.h`), which is the sub-simulation's StaticData and
> the only place any of them is spelled. `Move()`, its engine movement-input call, and the
> per-Tick walk-speed-cap resync were all deleted in the same change.

> ⭐ [movement-sim task 19] TASK 15 COULD ONLY SWITCH IT OFF; THIS TASK REMOVED IT. What
> stood here were three belt-and-braces disable calls, plus one include kept alive on
> purpose to serve them. The calls went with the base class that declared their accessor,
> the include went with the calls, and there is no component left to disable.

> ⛔ WHAT KEEPS THE CAPSULE SINGLE-AUTHORITY IS UNCHANGED, AND IT IS A PAIR:
> `brawlerMovementSimulation::PhysicsSetup::body.simulatePhysics = true` makes the physics
> factory's adopt-root pass simulate THIS capsule, and `StaticData::drivesBody = true` makes
> the sub-simulation the one thing that writes it. `simulatePhysics` alone leaves a free
> rigid body nobody drives; `drivesBody` alone would put the sim back in a fight with
> whatever else moved the component. See the paired comments on `StaticData::drivesBody` and
> `PhysicsSetup::body` in `BrawlerMovementSimulation.h`.

**Correction (R0).** The "paired comments" no longer exist. `BrawlerMovementSimulation.h` was
converted, and the `simulatePhysics` half of the pair is now a `static_assert` on
`kCharacterCapsuleBody` whose message names both halves. `StaticData::drivesBody` defaults to
`true` at its declaration.

### 1.2 The capsule in the Jolt configuration (og-simulationscheduler-withjolt task 19)

Everything above was written for the former **Chaos configuration** (removed by og-session-runtime
tasks 3–6), where the Chaos factory's adopt-root branch took this capsule as the character's root body,
simulated it, and the engine's end-of-physics sync moved it to the physics result, interpolated two
steps behind.

In the **Jolt configuration** (the default since task 18 and the only one since og-session-runtime
task 3; the former switch is `OGBrawlerSimulationManager-rationale.md` §18) the capsule is **render-only**:

* **The simulated body is not this component.** It is a Jolt slot body that `JoltWorld` builds from
  the movement descriptor (`kCharacterCapsuleBody`, 42 / 96, `isRoot`); the descriptor's
  `simulatePhysics` makes that slot body dynamic. Nothing adopts this capsule and no factory applies a
  descriptor to it, so it keeps the Pawn collision profile from the constructor for its whole life.
* **It does not simulate.** `tryRegister` (the session's since og-ue-simulationcomponentandmanagersplit task 28), on the registration's Ready path
  (`TickDriverBackendUImpl::onRegistered_GameThread`),
  switches its physics simulation off and logs one `[SimHost.RenderTarget]` line per character with
  `capsuleSimulatesPhysics=0` and the names of the character's components that still simulate. Only
  `CameraAxis` is expected there (§3).
* **One writer.** The render sync is the only thing that moves it: once per frame, at the end of
  physics, og-simulation's presenter, through `UERenderTargetTable::applyRootPose`, teleports the actor to the
  simulated root body's pose interpolated two steps behind the host time (`og.Render.InterpolationDelaySteps`),
  as the former Chaos configuration's engine sync did. Guard G-03 names the writer.
* **It stays input.** The capsule is still the mouse-aim plane point
  (`UOGBrawlerInputCollectionComponent::updateGameThreadCache`) and the camera boom's anchor, so the
  rendered pose feeds the aim the next simulated tick reads, as it did under Chaos.
* **The size contract holds.** G-01's `checkf` is in `tryRegister` (the former Chaos configuration's
  was in its factory): the slot body is built from the descriptor, so a capsule of a different size would
  put the aim plane and the camera off the simulated body.

## 2. The capsule's physical material

> [movement-sim task 15] Friction 0 / restitution 0, assigned to the capsule as a
> primitive phys-material OVERRIDE in the constructor. Held as a UPROPERTY so the
> default subobject is rooted for the lifetime of the CDO/instance and cannot be
> collected out from under `SetPhysMaterialOverride`. Restitution 0 is load-bearing:
> step 6' of the movement sub-simulation adopts the solver's positional push-out, so a
> bouncy capsule would feed a rebound straight back into the movement state.

> ⭐ FRICTION 0 / RESTITUTION 0 ON THE CAPSULE, and the mechanism is named: a
> `UPhysicalMaterial` default subobject assigned as the primitive's override, so it needs
> no content asset and cannot be un-set by a Blueprint that forgets to inherit one.
> RESTITUTION 0 IS LOAD-BEARING (revision 6): step 6' measures the solver's positional
> push-out and adopts it, so a bouncy capsule would feed a rebound back into the movement
> state. FRICTION 0 is recorded rather than relied on — the sim re-writes
> {position, velocity} every tick, so a tangential friction impulse has nothing to
> accumulate into. Mass is deliberately NOT asserted (revision 6: mass plays no part in
> the movement path).

The restitution prohibition was guard G-04, retired by og-session-runtime task 7b with its premise (guards §R).

**In the Jolt configuration the material is inert for gameplay** (og-simulationscheduler-withjolt
task 19): the capsule is not simulated (§1.2), and the Jolt slot body's friction and restitution come
from `JoltBodyDefaults.h`, whose `kAdoptedRootMaterial` gives the character's root body friction 0 and
restitution 0, the values this material carries. The
override call stays in `PostInitializeComponents` (G-17). The Chaos
configuration, where the material was live, was removed by og-session-runtime tasks 3–6 (the retirement
og-simulationscheduler-withjolt task 21 had planned), so G-04 guarded a value nothing simulated reads, and
og-session-runtime task 7b retired it.

### 2.1 Where the override is applied: `PostInitializeComponents`, not the constructor (shrink-install task 9)

**Correction to the first quote above.** The material subobject and its friction and restitution
are still authored in the constructor. The `SetPhysMaterialOverride` call moved to
`PostInitializeComponents` on 2026-09-26, and "in the constructor" is no longer true of it. Guard
G-17 forbids moving it back.

**Why the constructor was wrong.** The engine call chain, read in the engine source (UE 5.6,
`Engine/Source/Runtime/Engine/Private/`):

```
AOGBrawlerUECharacter::AOGBrawlerUECharacter()                 (native CDO: module load, GEngine == nullptr)
 └ UPrimitiveComponent::SetPhysMaterialOverride                PrimitiveComponentPhysics.cpp
    └ FBodyInstance::SetPhysMaterialOverride                   PhysicsEngine/BodyInstance.cpp
       ├ PhysMaterialOverride = NewPhysMaterial
       ├ UpdatePhysicalMaterials()
       │   ├ GetSimplePhysicalMaterial()    → !GEngine → LogPhysics Error #1, returns nullptr
       │   └ GetComplexPhysicalMaterials()  → !GEngine → LogPhysics Error #2, returns
       └ UpdateMassProperties()
           └ GetSimplePhysicalMaterial()    → !GEngine → LogPhysics Error #3
```

That gives exactly the three lines every process logged. Nothing else in `Source/` or `Plugins/`
calls `SetPhysMaterialOverride`, `UpdatePhysicalMaterials`, `GetSimplePhysicalMaterial` or
`GetComplexPhysicalMaterials` (grep, 2026-09-26). On a spawned instance `GEngine` exists, so the
same call worked. Only the class default object logged, but the cook counts those lines as errors
and fails.

**Why not `if (!HasAnyFlags(RF_ClassDefaultObject))` around the constructor call.** The engine's
error text suggests that fix, and for this class spawned directly (`DefaultPawnClass` is the C++
class, §3) it would behave the same. It would also leave the override `None` on every class default
object, Blueprint ones included. In `FObjectInitializer::CreateDefaultSubobject`
(`CoreUObject/Private/UObject/UObjectGlobals.cpp`), a subobject whose owner's archetype is a
Blueprint (or any template that is not the class default object) is queued in `ComponentInits`.
`InitSubobjectProperties` then runs after the constructor and copies every property of the capsule
from the archetype's capsule, `BodyInstance` included. The override set in the constructor would be
overwritten with `None`. That would silently break the "cannot be un-set by a Blueprint" claim
quoted above. This is read from the engine source, not run: no Blueprint subclass is spawned today.
Applying the override from code in `PostInitializeComponents` runs on every instance, whatever its
archetype.

**Why `PostInitializeComponents` is early enough.** The capsule's body is created at component
registration, with the default material. `SetPhysMaterialOverride` on a registered body pushes the
material onto the existing shapes (`UpdatePhysicalMaterials`) and recomputes mass
(`UpdateMassProperties`). Both happen before `BeginPlay`, and `UOGBrawlerSimulatableComponent::BeginPlay`
is where the physics factory adopts the capsule. So the adopted body, and the first simulated step,
already carry friction 0 and restitution 0. No code in this project sets a mass override, so the
recomputed mass is what the engine derives from the override material.

**Evidence (runtime, not reasoning).** Headless standalone runs of ThirdPersonMap
(`UnrealEditor-Cmd <uproject> /Game/ThirdPerson/Maps/ThirdPersonMap -game -nullrhi -unattended`
with `-ExecCmds="getall CapsuleComponent BodyInstance, …, quit"`):

| run | `LogPhysics: Error` lines | spawned pawn `…OGBrawlerUECharacter_0.CollisionCylinder.BodyInstance` | capsule material restitution / density |
|---|---|---|---|
| before (constructor call), 20:31 | 3 | `PhysMaterialOverride="BrawlerCapsulePhysMat"` | 0.000000 / not read |
| after (`PostInitializeComponents`), 20:52 | 0 (and no `Error:` line of any kind) | `PhysMaterialOverride="BrawlerCapsulePhysMat"` | 0.000000 / 1.000000 (the engine default material is also 1.000000, so the recomputed mass is unchanged) |

## 3. Constructor settings: camera, networking, cosmetic components

Trailing and one-line comments removed from the constructor, with their status:

| removed comment | status |
|---|---|
| `// Don't rotate when the controller rotates. Let that just affect the camera.` | true (the three `bUseControllerRotation*` are `false`) |
| `// Create a camera boom (pulls in towards the player if there is a collision)` | describes `USpringArmComponent`'s default collision test; kept as history |
| `// The camera follows at this distance behind the character` (on `TargetArmLength = 900`) | the default is `dAttackCameraBehaviour::kBoomLengthAtTargetPitch` since task 9 (900; 1200 since og-ground-aligned-attacks task 15, 2500 since its task 18); once the pawn is locally controlled, `applyCameraStateToBoom` overwrites it on the seed and on every `Tick` with the orbit camera's length (§14) |
| `// Rotate the arm based on the controller` (on `bUsePawnControlRotation = false`) | **false** — the value is `false`, so the arm does NOT follow the controller; the camera is driven by `dAttackCameraBehaviour` in `Tick` (R0, §13) |
| `// Create a follow camera`, `// Attach the camera to the end of the boom …`, `// Camera does not rotate relative to arm` | true |
| `// Create a PhysicsComponent` | **false** — no physics component is created (R0, §13) |
| `//a Camera settings` (above `m_cameraAxis`) | label only |
| `// Higher = more updates per second`, `// Always relevant for network updates`, `// Distance at which the character is culled from the network updates` | true, restate the identifiers |

> Tracks the Chaos async-physics tick rate (60 Hz; Config/DefaultEngine.ini
> AsyncFixedTimeStepSize). Replicating faster than the sim produces new states
> just wastes bandwidth, so this moves in lockstep with the tick-rate flip (T15).

Verified: `Config/DefaultEngine.ini` sets `AsyncFixedTimeStepSize=0.016667`. Since task 25 this
frequency also bounds how soon a client learns its pawn's `SimCharacterIdValue` after the
authority assigns it (§9).

**In the Jolt configuration** the step rate is the simulation scheduler's, not Chaos's async tick:
the frame host steps at the same 60 Hz, from the same fixed step size, so the frequency still matches
the rate at which the simulation produces new states (og-simulationscheduler-withjolt task 19).

`m_cameraAxis` is a simulating sphere in the engine's own (Chaos) physics scene, in the Jolt configuration as it was
in the former Chaos configuration (removed by og-session-runtime tasks 3–6). It is cosmetic: it feeds no
simulation, and the narrow-world ruling of og-simulationscheduler-withjolt keeps cosmetic physics on
Chaos. It is the one component the `[SimHost.RenderTarget]` line (§1.2) lists as still simulating.

> [movement-sim task 15] ⛔ ACTOR MOVEMENT REPLICATION OFF (R6). The capsule's pose is
> carried by the simulation's own state wire and reproduced on every peer by
> `brawlerMovementSimulation::integrate` step 5, then corrected through the resim path.
> Leaving UE's actor-movement replication on would put a SECOND, unsynchronised copy of
> the same pose on the wire and fight the correction with visible rubber-banding.

Guard G-05.

> [movement-sim task 19] THE INHERITED SKELETAL-MESH COMPONENT IS GONE with the base class.
> It was `SetVisibility(false)` at construction from its first commit, and nothing in this
> module ever animated off it: the visible body is `HumanoidMesh` below, a
> `UProceduralMeshComponent` built in C++ from `HumanoidVisualization`.
> ⚠ STATED PRECISELY: the SPAWNED pawn uses no skeletal mesh — `OGBrawlerUEGameMode` sets
> `DefaultPawnClass` to this C++ class DIRECTLY. `Content/ThirdPerson/Blueprints/`
> `BP_ThirdPersonCharacter.uasset` (last touched 2024-02-08, referenced by no other asset
> and by no map) does still assign a mannequin and an AnimBP to the component this task
> removed — which is why the honest claim is about the spawned pawn, not about the project.

Verified 2026-09-26: `AOGBrawlerUEGameMode`'s constructor assigns
`DefaultPawnClass = AOGBrawlerUECharacter::StaticClass()`, and the `.uasset` still exists. The
asset-reference claims were not re-checked (binary assets).

## 4. The humanoid mesh

> [movement-sim task 15] THE CAPSULE HOVERS NOW, so the feet no longer sit at
> `-CapsuleHalfHeight`. `brawlerMovementSimulation`'s hover servo holds the capsule
> CENTRE at `rideHeight` above the surface, so the mesh must drop by the half-height AND
> the ride height for the feet to touch the ground.
> ⚠ THE 10.f MIRRORS `m_movementStaticData.rideHeight` (`SimulatableBrawlerTypes.h`, the
> one place it is authored) exactly as the 42/96 capsule dimensions mirror
> `InitCapsuleSize` above — the sub-simulation is engine-free and cannot read this file,
> so the pairing is maintained by hand. CHANGE BOTH TOGETHER or the character walks with
> its feet 10 cm into, or 10 cm above, the floor.

Verified: `SimulatableBrawlerTypes.h` passes `/*rideHeight=*/ 10.f`. Guard G-06. A
`static_assert` was not possible: `rideHeight` is a constructor argument of a runtime-built
`StaticData`, not a `constexpr` this file can read.

> The one dynamic instance the tint is written to. Created lazily because
> RebuildHumanoidMesh() re-applies the BASE material to every section.

> ⛔ MUST BE LAST. Every createSection above sets the BASE material, so a rebuild
> silently reverts the brawler tint. This re-applies it. Do not move this above
> the sections, and do not drop it when adding a fourth section.

Dropping the call is guard G-07. **Moving it above the sections** is an ordering prohibition,
which a tag cannot stop (rule §9.3, `no (ordering)`), so it lives here with no tag: the call must
stay after the last `createSection`, including any section added later.

> `Color` is BasicShapeMaterial's vector parameter. A wrong name here fails
> SILENTLY — the mesh renders in the base tint and nothing logs — so it is
> named once, at this single write site, rather than being spread around.

Guard G-13.

> RebuildHumanoidMesh() re-applies the BASE material to every section, so the
> MID must be re-applied after any rebuild, not just once at possession.

Since og-input-latency P7-4 the tint is first applied when the sim id is known, not at possession
(§5). The point about rebuilds is unchanged.

## 5. Brawler colour — derived from the sim id on every peer (og-input-latency P7-4)

A brawler's tint is `vizPalette::kBrawlerPalette[vizPalette::tintIndexFor(id)]` for its `SimCharacterId`,
where `tintIndexFor` returns `(toStorageKey(id) - 1) % kBrawlerPaletteCount`. The palette, `tintIndexFor` and
their `static_assert`s live in og-brawler's `Presentation/VizPalette.h` since og-brawler-bevy task 33; before
that they were in this file, with `tintIndexFor` named paletteIndexFor. `GetBrawlerColor()`
computes it on every peer from the replicated `SimCharacterIdValue`. Nothing about the colour
replicates: the engine lane carries only the 1 B id it already carried. The `FLinearColor`
property this replaced was four floats, 16 B per pawn. While the id is `SimCharacterId::None` the tint is
`FLinearColor::White`: on the authority before registration assigns the id, on a client before it
replicates in. `GetBrawlerColor()` forwards to `vizPaletteUImpl::brawlerColor`, which holds that branch, and a
`checkf` after the branch keeps `None` out of `tintIndexFor`, where `0 - 1` would wrap to entry 5, a real colour.

`ApplyBrawlerColor()` reads `GetBrawlerColor()`, and runs in three places:
* at the end of `RebuildHumanoidMesh` (G-07), which `PostInitializeComponents` calls. No id exists yet,
  so this applies white on every peer;
* on the authority, at the end of `SetAuthoritativeSimCharacterId` (G-22), because the engine runs no
  RepNotify for the authority's own write;
* on a client, in `OnRep_SimCharacterIdValue`, when the id replicates in. The id keeps its plain
  `DOREPLIFETIME` (G-10), so every client learns every brawler's id, and from it the colour.

What the derivation gives, each checked against the tree:
* **The same colour on every peer.** Every peer computes from the same byte. The authority assigns
  it once, and it never changes: `SetAuthoritativeSimCharacterId`'s assign-once `checkf`, and
  `SimCharacterId-guards.md` G-01.
* **One colour per brawler, so split-screen siblings differ.** Each local player's pawn registers on
  its own and gets its own id.
* **A re-joining player gets the next colour.** `SimCharacterIdAllocator::allocate` counts up from 1
  and never reuses an id, so a re-join's new pawn gets the next id and the next palette entry.
* **Per session, not per process.** The allocator is a member of the authority manager's
  `BrawlerRosterUImpl`, one per world, so each session's first brawler (id 1) gets entry 0. The
  counter it replaced was a file-scope variable, shared by every PIE world in one editor process and
  never reset.
* **The wrap.** The palette has 10 entries: ids 1 to 10 get distinct tints, and id 11 gets id 1's.
  The `static_assert`s pin ids 1 → 0, 10 → 9 and 11 → 0. The bound below ("the first
  `kBrawlerPaletteCount` possessions of a run get distinct tints") now reads "the first 10 ids of a
  session".
* **When the tint appears.** On the authority it appears at registration, not at possession. The
  id is assigned at least two frames after the component's `BeginPlay` (§6.2), so a new brawler is
  white for those frames. Before P7-4 the authority tinted in `PossessedBy`.

**History: the possession counter, until P7-4.** The comments below are the shipped bytes from
before P7-4. They describe a server-assigned, replicated colour taken from a possession counter.
Where a quote no longer holds, a correction follows it.

> BRAWLER COLOUR — a distinct tint per brawler, server-assigned, replicated.
>
> ⛔ KEYED PER BRAWLER, NOT PER CONNECTION. This game supports couch co-op:
> AOGBrawlerPlayerController::JoinLocalPlayer calls CreatePlayer(ControllerId=-1),
> so several players share ONE connection. Anything keyed on the connection or its
> address gives every sibling on a couch the same colour. The counter below is
> bumped once per POSSESSION, which is per brawler.
>
> Stable for a whole run, deliberately NOT stable across runs: a
> leaver's slot is never reused, so a rejoining player gets the next colour rather
> than their old one.

Verified: `AOGBrawlerPlayerController::JoinLocalPlayer` calls
`UGameplayStatics::CreatePlayer(world, /*ControllerId=*/-1, …)`. Since P7-4 the key is the sim id,
which is also per brawler, and a re-join still gets the next colour (above).

> Hand-picked so neighbours stay distinguishable for a colour-blind reader and
> against the level's grey; 10 entries for a 6-brawler target, so the wrap below
> is a safety net rather than an expected path.

The palette entries carried trailing colour names: red, blue, amber, green, violet, cyan,
orange, pink, lime, indigo. ⚠ "a 6-brawler target" disagrees with every other figure in the
tree (the advisory `kPreDietCharacterCap` is 4 and `brawlerRingout::kMaxSpawnPoints` was 4 until T18 raised it to 8, and
the block below says "≤ 4-player session"); recorded as stale (§13).

> ⭐⭐ [ringout task 10] THE SCOREBOARD NOW DRAWS THIS TINT INSTEAD OF A RAW CHARACTER
> ID, so two brawlers sharing one is no longer merely confusing in the world — it makes
> two ROWS OF THE BOARD indistinguishable, which is the one thing that column exists to
> prevent. The `%` wrap below is what could do it, and this is the gate that says it
> cannot for any board this project can draw.
>
> ⛔ THE BOUND IS THE SCOREBOARD'S OWN ROW CAP, NOT A FOURTH COPY OF THE 4. The board
> draws at most `kScoreboardMaxRows` rows, so it needs at least that many distinct tints;
> naming that constant rather than writing a literal is what stops this becoming yet
> another mirror of `kPreDietCharacterCap` / `brawlerRingout::kMaxSpawnPoints` — a
> duplication that OGBrawler/docs/BrawlerScoreboardVisualization-rationale.md section 8
> calls out by name. It is also the STRONGER bound: the advisory character cap is 4 and
> the row cap is 8.
>
> ⚠ WHAT THIS DOES *NOT* PROMISE, WRITTEN DOWN BECAUSE THE ASSERT LOOKS STRONGER THAN IT
> IS. The counter is bumped once per POSSESSION and never reclaims a leaver's index, so
> the guarantee is "the first `kBrawlerPaletteCount` possessions of a run get distinct
> tints", not "no two concurrent brawlers ever share one". A run with enough joins and
> rejoins to wrap past ten CAN hand a newcomer the tint of a fighter who never left. That
> is pre-existing behaviour of the palette, unchanged here, and it is far outside the
> ≤ 4-player session this mode is built for — but it is the honest bound.
>
> ⛔ THIS ASSERT IS ONE OF ONLY THREE MECHANISMS THAT REACH A `Source/OGBrawlerUnreal`
> FILE (finding F26: the compiler, a lint's file glob, and a pure header a Catch2 case
> can read). Shrinking the palette below the row cap is a compile error, not a review
> finding.

Verified: `kScoreboardMaxRows = 8u`, `kPreDietCharacterCap = 4`, `kMaxSpawnPoints = 8u` (4u until og-brawler-uploadtosteam T18, 2026-09-29), and
`BrawlerScoreboardVisualization-rationale.md` §8 is the `kScoreboardMaxRows` section. The
`static_assert` enforces the bound, so it has no guard. Since P7-4 the index is the sim id, not a
possession counter. The honest bound is unchanged in shape: a session with more than ten
registrations (joins and re-joins) can give a newcomer the tint of a brawler who is still playing.

> ⛔ SERVER-ONLY. Never read or written on a client — a client's count would
> diverge from the authority's and hand two brawlers the same tint.

> Authority only: PossessedBy does not run on clients, but HasAuthority() is
> stated rather than assumed because the counter must never advance twice.

> The listen-server's own pawn gets no OnRep, so apply here too.

Until P7-4, `gNextBrawlerColorIndex` had one reader and one writer, both inside `PossessedBy`'s
`HasAuthority()` branch. That branch was guard G-14, and the host's self-apply was guard G-15. Both
are retired: the counter and the branch are deleted, and G-15's reason moved to G-22. The counter
was a file-scope variable, so it was per process and never reset: it kept counting across PIE
sessions in one editor process, which only moved which colour came first.

## 6. Replicated state on this class

Two properties replicate: `RingoutScore` and, since task 25, `SimCharacterIdValue`. Both use a plain
`DOREPLIFETIME` (guards G-09, G-10). Since og-input-latency P7-4, `SimCharacterIdValue` has a
RepNotify, `OnRep_SimCharacterIdValue`, which applies the tint (§5). `BrawlerColor` was a third
until P7-4 deleted it, together with its guard G-08. og-simulationscheduler-withjolt task 66's
`PhysicsSlotValue` was a fourth until og-input-latency task P5-8 deleted it, together with its guard G-20
(§9.1): since task P5-7 a client binds the slot its og-sim-net roster entry carries.

No component of the character replicates since og-input-latency task P5-8, which deleted the
`SimulatableNetSync` subobject (§15). From og-ue-simulationcomponentandmanagersplit task 20a until then that
subobject carried the correction state and the input RPC; before task 20a `UOGBrawlerSimulatableComponent` did.

> ⛔ REPLICATED. Purely cosmetic: it never reaches the engine-free simulation
> core, so it cannot affect determinism or the correction path.
> ⚠ [ringout task 5] IT IS NO LONGER THE ONLY REPLICATED STATE ON THIS CLASS —
> `RingoutScore` below is the second, and it is safe for exactly this reason.

**Correction (R0, task 25).** "The second" is now "one of three", and the third is **not**
cosmetic: `SimCharacterIdValue` is the simulation character id. It never enters a composite or
the correction wire (it rides pawn replication only, so it costs the correction wire 0 B), but
it is the value every peer registers the character under, so a wrong or missing value
changes which storage entry the peer simulates. The "safe because cosmetic" argument applied to
`BrawlerColor` and `RingoutScore` only, and since P7-4 to `RingoutScore` alone. `PhysicsSlotValue` (task 66, §9.1, deleted by
og-input-latency task P5-8) was not cosmetic either: it picked the Jolt bodies a character is simulated with, and it too
stayed off the correction wire.

### 6.1 `RingoutScore` never reaches the simulation core

> [ringout task 5] ⭐ THE REPLICATED RING-OUT SCORE — THE SCOREBOARD'S FIRST INPUT.
>
> ⛔ COSMETIC ON THE CLIENT, AND THAT IS THE PROPERTY THAT MAKES REPLICATING IT SAFE.
> Exactly the claim `BrawlerColor` above makes about itself: this value never reaches
> the engine-free simulation core. It is not in `simulatableBrawler::State`, not in any
> composite, has no `SerializableFields` specialization, rides no correction buffer and
> is read by nothing that integrates, rewinds or reconciles. A client that receives a
> wrong, stale or missing score draws a wrong NUMBER; it cannot desynchronise, cannot
> change a prediction and cannot make a resim land differently. The authority-side
> ledger it mirrors — `brawlerRingout::ScoreSystem`'s table — is likewise outside sim
> state, which is what task 4 built it that way for.
> ⇒ THE GREP THAT PROVES IT, in two parts, re-runnable, over the two engine-free core
>   trees (`Plugins/OGBrawler/.../og-brawler/` and `Plugins/OGSimulation/.../og-simulation/`):
>     1. The four identifiers that carry this value — `RingoutScore`,
>        `OnRep_RingoutScore`, `GetRingoutScore`, `SetAuthoritativeRingoutScore` — have
>        ZERO occurrences in either tree.
>        ⚠ Grep for the bare word and you get three hits. They are task 4's TEST-CASE
>        NAMES (`RingoutScore.TheAwardCostsTheCompositeNothing` and two more) quoted in
>        comments — a substring collision with a different symbol, not a read. Match the
>        identifier, not the word: `RingoutScore[^.A-Za-z0-9_]`.
>     2. Structural, and it is the stronger half: those trees contain no engine code at
>        all. Their only mentions of `AOGBrawlerUECharacter`, `UPROPERTY` and
>        `DOREPLIFETIME` are in comments and markdown. There is nothing there that COULD
>        read a `UPROPERTY` even if it named one.
>   Both commands, with their output, are in `impl_notes_ringout_5.md` §3.

Re-run 2026-09-26 over the `.h`/`.cpp` files of both core trees: part 1 (identifier form) has 0
hits, and part 2 has 0 non-comment hits. "The claim `BrawlerColor` above makes" refers to a
property P7-4 deleted (§6); the claim stands for the score. `impl_notes_ringout_5.md` is in the private
`brawler-ringout-gamemode` workspace, not in this repository.

> ⚠ SIGNEDNESS: `brawlerRingout::ScoreSystem` holds the score as `uint32_t`. This is
> `int32` because that is the integer width UE replicates, reflects and exposes without
> qualification; the push casts once, at the single write site below. One point per
> death makes either width unreachable overflow.

Verified: `ScoreSystem::m_scores` is `std::unordered_map<unsigned int, uint32_t>`. This is the
correction `BrawlerRingoutScoreSystem-rationale.md` §9 pairs with.

### 6.2 Replication conditions, and couch co-op

> ⛔ NOT COND_OwnerOnly — every client must see every brawler's colour.

That was `BrawlerColor`'s registration (guard G-08). P7-4 retired it with the property. The colour
now reaches every client through `SimCharacterIdValue`'s plain registration, G-10.

> ⛔⛔ [ringout task 5] NOT COND_OwnerOnly EITHER, AND HERE IT IS LOAD-BEARING RATHER
> THAN MERELY CORRECT. A scoreboard shows EVERYONE's score to EVERYONE: a viewer needs
> the other three rows far more than their own, which they could have read locally.
> ⚠ AND THIS PROJECT RUNS COUCH CO-OP — several brawlers share ONE connection, and only
> ONE of the pawns on that connection is that connection's owner. Under COND_OwnerOnly a
> four-player, two-machine session would replicate each machine's FIRST pawn and starve
> every sibling sitting next to it: player 2's scoreboard would show player 1's score,
> its own row frozen at whatever it last was, and both remote rows frozen at 0. The
> failure is silent, looks like "the score isn't updating", and reproduces only with
> more than one pawn per connection — which is the configuration the game is for.
> ⇒ The extra cost of the plain form is one int32 per character per CHANGE (the push
>   below writes nothing when the value is unchanged), not per tick.

> ⛔ PLAIN `DOREPLIFETIME`, NEVER `COND_OwnerOnly` — see `GetLifetimeReplicatedProps`.

**Correction (R0).** The couch co-op mechanism above is false. A split-screen player added with
`CreatePlayer` owns a `UChildConnection` whose parent is the machine's connection, and the engine
treats that parent as the owner: `UActorChannel::ReplicateActor` sets `RepFlags.bNetOwner` when
the owning connection is a child of the channel's connection (`DataChannel.cpp`, UE 5.6). So
`COND_OwnerOnly` would deliver every pawn on a machine to that machine, siblings included. What
it would starve is every **other** machine: the remote rows would freeze. The prohibition stands,
for the first reason the block gives (everyone's score is shown to everyone). The last line's
cost claim is also imprecise: without push-model replication the engine compares the property
against its shadow copy on every net update and sends only a change, whether or not the push
writes (§7).

**`SimCharacterIdValue`** (task 25) uses the plain form for two reasons, both guard G-10:
* not `COND_OwnerOnly`: every client must learn every character's id, because a client registers
  each remote proxy under that id. Under `COND_OwnerOnly` a proxy's id would never arrive, and
  the proxy's registration would wait until the retry budget's `checkf`;
* not `COND_InitialOnly`: the authority assigns the id inside
  `UOGBrawlerSimulatableComponent::resolveRegistrationKey`, at least two frames after the
  component's `BeginPlay` (`BeginPlay` calls the binding's `beginRegistration`, which schedules
  `tryInitializeWithManager` for the next tick, and that schedules `tryRegisterWithNewFramework`, which calls the hook,
  for the tick after; the loop is the binding's since og-ue-simulationcomponentandmanagersplit task 29). Assignment therefore
  normally lands after the pawn's first replication bunch has gone out. `COND_InitialOnly` would never send the id, and the
  client would wait until the 600-attempt `checkf`.

**`PhysicsSlotValue`** (og-simulationscheduler-withjolt task 66) used the plain form for the same two
reasons, guard G-20: every client binds every character, proxies included, in the slot the authority chose,
so it needs every character's slot; and the authority wrote the slot one frame after the component's
`BeginPlay` at the earliest (in the hook `initializeWithManager`, which the binding's `tryInitializeWithManager` calls),
which can be after the first bunch. og-input-latency task P5-8 deleted the property and retired G-20 (§9.1).

## 7. The score's two doors — one in, one out

> [ringout task 5] THE SCORE'S TWO DOORS — one in, one out.

`GetRingoutScore()`:

> The ring-out score as this peer last heard it. ⭐ THIS IS WHERE THE SCOREBOARD (task 6b)
> READS THE SCORE, on EVERY peer: on a client it is whatever `RingoutScore` last
> replicated in, on the authority it is whatever the push below last wrote. There is no
> second route and deliberately so — a HUD that reached into `ScoreSystem` on the
> authority and into this property on a client would be two code paths, one of which
> nobody ever looks at.
> ⚠ The scoreboard's OTHER two inputs are NOT here and must NOT be replicated again:
> dead and ticks-until-respawn are `brawlerRingout::State`, already on every peer via the
> correction wire. See `impl_notes_ringout_5.md` §4 for the exact accessors.

`GetBrawlerColor()`:

> ⭐ [ringout task 10] THE TINT THIS BRAWLER'S MESH IS WEARING — the SCOREBOARD'S SWATCH.
>
> ⛔ PRESENT AND CORRECT ON EVERY PEER, which is the property that lets the board draw a
> real colour on a client instead of a column of white. `BrawlerColor` is assigned
> server-side in `PossessedBy` from `kBrawlerPalette` and registered with a PLAIN
> `DOREPLIFETIME` — deliberately NOT `COND_OwnerOnly`; the reason is written at the
> registration and it is couch co-op. It therefore reaches a client's scoreboard by
> exactly the same route `RingoutScore` above does, and column one works on a client for
> exactly the reason column two does.
>
> ⚠ THE SCOREBOARD DROPS THE ALPHA. `brawlerScoreboardVisualization::ScoreboardInk` is
> three channels; the swatch is opaque on purpose, because a translucent swatch is a
> different colour to the eye over a bright scene than over a dark one, and "which
> fighter is this" must not depend on what is behind the board.
>
> ⚠ IT IS COSMETIC, LIKE THE PROPERTY ITSELF. Nothing here reaches the engine-free
> simulation core; see the note at `BrawlerColor`'s declaration.

"The reason is written at the registration and it is couch co-op" is imprecise: the
`BrawlerColor` registration gave "every client must see every brawler's colour"; the couch co-op
argument was at `RingoutScore`'s registration, and §6.2 corrects it. `ScoreboardInk` is three
floats (`r`, `g`, `b`): verified.

**Correction (og-input-latency P7-4).** "`BrawlerColor` is assigned server-side in `PossessedBy`" and
the plain `DOREPLIFETIME` no longer hold. `GetBrawlerColor()` derives the tint from the sim id (§5),
and the colour reaches a client's scoreboard through `SimCharacterIdValue`'s plain registration
(G-10). The rest stands: the colour is on every peer, it is cosmetic, and the swatch drops the alpha.
The function is no longer a `FORCEINLINE` member in the header; it is defined in the `.cpp` (beside
the palette until og-brawler-bevy task 33 moved the palette to og-brawler, §5). Its one caller outside
this file, the scoreboard's gather, needed no edit.

`SetAuthoritativeRingoutScore()`:

> ⛔ AUTHORITY ONLY, AND IT IS A NO-OP WHEN THE VALUE IS UNCHANGED.
> Called once per character per game-thread post-physics pass by
> `ASimulationManagerUImpl::OnPostPhysicsStep`. The unchanged-value early-out is the
> whole reason this is a method rather than a public field: replication marks a property
> dirty on ASSIGNMENT, not on change, so an unguarded per-pass write would put a
> never-changing score on the wire 60 times a second, for every character, forever.

> [ringout task 5] THE SINGLE WRITE SITE FOR THE REPLICATED SCORE.

> ⛔ HasAuthority() IS LEGITIMATE HERE, AND THAT IS WORTH STATING BECAUSE IT IS NOT
> LEGITIMATE ON THE PUSHER. `ASimulationManagerUImpl` sets `bReplicates = false`, which
> pins its Role to authority on every peer and makes `HasAuthority()` a CONSTANT there —
> that file warns about it twice and the push uses the world-level `GetNetMode()` test
> instead. This class is an `APawn`, whose constructor sets `bReplicates = true`, so its
> Role is genuinely assigned by the network and this test genuinely discriminates. It is
> a `checkf` rather than a silent early-out because a client reaching this is a routing
> defect, not a condition to tolerate: the value would be overwritten by the next
> correction from the server anyway, hiding the bug.

**Correction (R0).** Two parts are false. (1) The push is gated on `!runsPrediction()`, not on
`GetNetMode()`, and the manager's `HasAuthority()` warning is now one compile-time poison (a
`#define` in `OGBrawlerSimulationManager.cpp`), not two warnings. This was already routed by
`OGBrawlerSimulationManager-rationale.md` §13.10. (2) The value would be overwritten by the next
**replication** of `RingoutScore`, not by a correction: the score is not on the correction wire
(§6.1). The rest is true: `AOGBrawlerSimulationManager`'s constructor sets `bReplicates = false`, and
`APawn`'s constructor sets `bReplicates = true`.

> ⛔ THE UNCHANGED-VALUE GUARD. See the declaration: UE marks a replicated property dirty
> when it is ASSIGNED, and the comparison is against the last SENT value only for
> properties the replication system re-compares — which costs the comparison on the
> server for every character every net update. Returning here makes the common case (no
> death this pass, i.e. almost every pass) cost one int compare and nothing else.

**Correction (R0).** "Marks a property dirty on ASSIGNMENT" is false for this class. Push-model
replication is not used here (no `bIsPushBased` and no `MARK_PROPERTY_DIRTY` in the module), so
the replication layout compares every replicated property against its shadow copy on every net
update and sends only what changed. An unguarded per-pass write of an unchanged score costs one
assignment and puts nothing on the wire. The early-out is harmless and cheap, and it is **not**
load-bearing for bandwidth, so it carries no guard.

> ⚠ NO `OnRep_RingoutScore()` CALL HERE, and the asymmetry with `PossessedBy`'s
> `ApplyBrawlerColor()` is deliberate. That one self-calls because the listen-server
> host's own pawn gets no OnRep and the tint would otherwise never be APPLIED. Nothing
> is applied here — the scoreboard reads the property directly — so a self-call would
> only duplicate the diagnostic line on the host and make the log lie about which side
> received what.

Guard G-12 (an absence tag at the end of the function). Since P7-4 the tint's self-call is the
last statement of `SetAuthoritativeSimCharacterId` (G-22), not in `PossessedBy`.

## 8. `OnRep_RingoutScore` — the client-side arrival line

> [ringout task 5] For OGBLOG_G — OnRep_RingoutScore's one diagnostic line. The sink it
> routes through is installed on BOTH roles by ASimulationManagerUImpl::BeginPlay.

Verified: `AOGBrawlerSimulationManager::BeginPlay` calls `ogblog::setGlobal` in both its authority and
its client branch. *Since og-ue-simulationcomponentandmanagersplit task 27b* the call is the brawler's hook
`BrawlerSessionGameUImpl::installGameLoggers`, which the session's `beginPlay` calls in both branches, from
`AOGBrawlerSimulationManager::BeginPlay`. The sink is one process-global, so in a single-process PIE the last manager
to begin play owns it.

> [ringout task 5] ⭐ CLIENT-SIDE ARRIVAL. There is no client-side WORK to do — the
> scoreboard reads `GetRingoutScore()` at draw time and nothing is derived from the value —
> so this hook exists for the one thing prose cannot give task 8's PIE run: a per-peer,
> per-change record that the value CROSSED THE WIRE. Replication behaviour is not reachable
> from the low-level-test target, so this line is the live verification.
>
> CADENCE: one line per character per score CHANGE, which is at most one per death tick.
> ⛔ THE `[Warning]` PREFIX IS DELIBERATE AND IS NOT NOISE-BLINDNESS. `ogblog`'s sink routes
> every message to `LogOGBrawler`, which `Config/DefaultEngine.ini` ships at `=Warning`, so a
> bare `[Ringout.*]` tag is INVISIBLE in a default PIE run. The prefix raises this one line
> above that setting. (⚠ `ScoreSystem::postIntegrate`'s own `[Ringout.score]` award line has
> no prefix and IS silent by default — task 8 must raise `LogOGBrawler` to see the authority
> half. Reported in `impl_notes_ringout_5.md` §6.)
>
> ⚠ The sink is installed by `ASimulationManagerUImpl::BeginPlay`. A score arriving before
> that — which requires the manager to be missing, i.e. no simulation at all — is swallowed.

**Correction (R0).** `Config/DefaultEngine.ini` now ships `LogOGBrawler=Verbose`, not `Warning`.
Both the bare `[Ringout.*]` lines and this one print in a default PIE run, so the prefix is no
longer what makes the line visible. It is kept because it is harmless and it still survives a
lowered verbosity. It carries no guard. The routing half is true: the sink maps a `[Warning]`
prefix to `UE_LOG(LogOGBrawler, Warning, …)`.

> ⛔ THE SIM ID, NOT THE PAWN'S. See GetSimCharacterId() - every other `id=%u` in the
> simulation's logs is the SimmableUpdateComponent's, so printing the pawn's would make
> this line unjoinable with the [Ringout.death] and [Ringout.spawnSlot] lines beside it.

**Correction (R0, task 25).** Since task 25 every `id=%u` is the peer-stable `SimCharacterId`
carried on this pawn, not the component's `GetUniqueID()`. The prohibition stands and is guard
G-11: `%u` also accepts `GetUniqueID()`'s `uint32`, so the compiler does not catch that
substitution.

## 9. The simulation character id (task 25)

`SimCharacterIdValue` is a replicated `uint8`, the carrier of the `SimCharacterId` type declared
in `OGBrawler/SimCharacterId.h`. `GetSimCharacterId()` returns it as `SimCharacterId`, and
`SetAuthoritativeSimCharacterId()` is its one write site.

The declaration's pre-task-25 prose, kept as history:

> ⭐ THE JOIN KEY — the id this character is known by INSIDE the simulation, on every peer.
>
> ⛔ IT IS NOT `AActor::GetUniqueID()` ON THIS PAWN, AND THAT DISTINCTION IS THE WHOLE
> REASON THIS ACCESSOR EXISTS. Every id in the simulation — `SimulationObjectStorage`'s
> key, `brawlerRingout::ScoreSystem`'s roster key, `SpawnSlotAllocator`'s table, the
> input-history rings, every `id=%u` in every `[Ringout.*]` log line — is the
> `USimmableUpdateComponent`'s `GetUniqueID()`, because that is what
> `tryRegisterWithNewFramework` passes to `tryRegister`. The pawn's own id is a DIFFERENT
> number, and a scoreboard that joined on it would silently match nothing.
>
> ⭐ THIS IS HOW THE SCOREBOARD (task 6b) JOINS ITS THREE INPUTS. Iterate
> `AOGBrawlerUECharacter` actors for the SCORE (`GetRingoutScore()`, replicated, present
> on every peer), key each row by this id, and read DEAD and RESPAWN-AT-TICK for that same
> id out of the simulation — see the note on `GetRingoutScore` and
> `impl_notes_ringout_5.md` §4.
>
> Returns 0 if the component is missing, which cannot happen on a constructed pawn.

> [ringout task 5] The join key. See the declaration for why it is not GetUniqueID().

**Correction (R0, task 25).** The id is no longer the component's `GetUniqueID()`, and the
"component is missing" case no longer exists: the accessor reads `SimCharacterIdValue`. What is
true today:
* The authority assigns the id once, through `BrawlerRosterUImpl::allocateSimCharacterId` (the manager's until og-ue-simulationcomponentandmanagersplit task 23)
  (count-up 1..255, never reused; see `SimCharacterId-guards.md` G-01), and
  `UOGBrawlerSimulatableComponent::resolveRegistrationKey` (the component's own `tryRegisterWithNewFramework` until
  og-ue-simulationcomponentandmanagersplit task 29) writes it here with
  `SetAuthoritativeSimCharacterId`. Its three `checkf`s enforce authority-only,
  never-`None` and assign-once.
* The value is `SimCharacterId::None` (0) until the authority assigns it, or on a client until it
  replicates in. A client's registration waits for a non-zero id.
* The id is **peer-stable**: the same character has the same id on every peer. The standing
  fact "ids are per process" is retired by this task.
* The pawn's own `AActor::GetUniqueID()` is still a different number, and a join on it still
  matches nothing. Since task 25 the accessor's return type is a distinct `enum class`, so passing
  it where `unsigned int` is expected, or `GetUniqueID()` where `SimCharacterId` is expected, is a
  compile error. A call site converts explicitly with `toStorageKey`. The scoreboard's join
  (`ScoreboardDisplay-rationale.md` §2.1) is unchanged in shape.
* `GetSimCharacterId()`'s `static_assert` pins `SimCharacterIdValue` to exactly the underlying
  byte of `SimCharacterId`.

### 9.1 The Jolt physics slot (og-simulationscheduler-withjolt task 66)

> **History.** og-input-latency task P5-8 deleted `PhysicsSlotValue`, its two accessors and its `DOREPLIFETIME`, and
> retired its guard G-20. Since task P5-7 the authority records the slot it chose in the session
> (`UESimulationSession::recordAuthoritativeSlot`, which carries the three `checkf`s the write site had), og-sim-net's
> roster carries it to every client, and a client binds the slot its roster entry carries
> (`UESimulationSession::physicsSlotFor`, through `BrawlerSessionHooksUImpl::callWithSlotRequest`). Why a slot travels at
> all, the first bullet below, is unchanged. The text below describes the property as it stood until P5-8.

`PhysicsSlotValue` is a replicated `uint8` carrying the Jolt world slot the authority chose for this
character: 0 means "no slot yet", any other value is the slot plus one. `GetPhysicsSlot()` returns it as
an optional slot, empty for 0, and `SetAuthoritativePhysicsSlot()` is its one write site.

* **Why it exists.** The Jolt world keeps a fixed set of bodies per slot, created once with fixed body ids,
  so a character's body ids are its slot's. Jolt orders contact solving by body id, so two peers that put
  the same character in different slots can solve a contact between characters in a different order and
  drift apart by rounding. The simulation id cannot double as the slot: ids are never reused, so an id
  taken modulo the slot count collides after joins and leaves. So the authority chooses the slot and
  replicates it here, and every client binds the character in that slot (`TickDriverBackendUImpl-rationale.md`
  §3, the slot table).
* **Who writes it.** The Jolt host's slot acquire on the authority (og-simulation-jolt's `JoltTickWorldHost` calls
  the publish `TickDriverBackendUImpl::callWithSlotRequest` passes, since og-tickdriver task 10), the first time the
  character asks for a slot (from `registerVizVolume`, called by the component's registration hook
  `initializeWithManager`, which the binding's `tryInitializeWithManager` calls since task 29). Its three `checkf`s enforce authority-only, an in-range slot and
  set-once: a character keeps its slot until it leaves, and a pawn that leaves is destroyed, so a
  second write would be a bug. A `static_assert` pins that slot + 1 fits the byte.
* **Who reads it.** Only the Jolt configuration's acquire, on a client, where it is the only input to
  the slot choice. The property existed in both configurations while there were two, because a reflected
  member cannot sit inside a custom preprocessor block (task 51's arm rule) and the pawn carries no backend
  arm; the former Chaos configuration (removed by og-session-runtime tasks 3–6) never wrote or read it.
* **Cost.** One byte per character, sent when it changes, which is once. It never enters a composite or
  the correction wire, so the correction wire format does not change.

## 10. Input mapping context — four add sites

> Client-side mirror of PossessedBy's IMC-add. Fires when the server-
> authoritative Controller pointer replicates to this client-side pawn.
> Required in PIE-as-client / dedicated-server-client setups where
> PossessedBy is server-only.

> Belt-and-suspenders IMC-add — works for LP0 at game start (BeginPlay
> deferred until after possession). For mid-game-spawned pawns (LP1+),
> PossessedBy and OnRep_Controller cover the cases this site misses;
> SetupPlayerInputComponent re-adds after the translator is initialized.

> Server-side hook for mid-game-spawned pawns: fires after Controller is
> wired, which BeginPlay's IMC-add misses because BeginPlay can run before
> Possess on the server.

> Client-side mirror: in PIE-as-client / dedicated-server-client setups
> PossessedBy fires only on the server. On the client, the Controller
> pointer replicates in and OnRep_Controller fires here.

> Initialize translator here — SetupPlayerInputComponent runs before BeginPlay (during possession).

> CRITICAL: for client-side mid-game-spawned pawns (LP1+ via CreatePlayer),
> the IMC-add calls in OnRep_Controller / PossessedBy / BeginPlay all fire
> BEFORE this initialize() because client-side possession/replication order
> is different from LP0's game-start order. Those earlier addToSubsystem
> calls are silent no-ops because m_inputTranslator's mapping context is
> still null. We re-add here so the joining LP's Enhanced Input subsystem
> actually receives the IMC and can match incoming gamepad events.

Verified: `InputMappingUETranslator::addToSubsystem` does nothing while its mapping context is
null. "this initialize()" means `InputCollection->initializeTranslator()`. The re-add is guard
G-16.

> Set up action bindings

> [movement-sim task 15] The character's own Move binding is GONE with the CMC path.
> The Move action now has exactly ONE consumer: `InputCollection::onMove`, which caches
> the stick for `buildPlayerInput()` to relay to the simulation on the physics tick.

## 11. `Tick`

> [movement-sim task 15] The per-frame walk-speed-cap resync is GONE with the CMC path.
> ⭐ [movement-sim task 17] AND THE WINDOW IT OPENED IS CLOSED. This block used to warn that
> `OGBrawler.MoveSpeed` had NO READER "until task 16" and that the console lever was inert.
> Task 16 has landed: `readMovementStaticDataCVars()` (MovementSchemeCVar.cpp) reads the cvar
> ONCE, when the manager builds its `StaticData`, into the movement sub-simulation's
> `maxWalkSpeed`. Mid-session changes are still ignored — that is the design, and each sink
> says so out loud — but the lever is no longer inert.

> rotate the character mesh

> [movement-sim task 19] The write to the inherited skeletal mesh's world rotation stood
> here and went with that component. It was a DUPLICATE: same `getRotationMatrix` call,
> same `(0, 1, 0)` default axis and same `tmpAimInput` as the `HumanoidMesh` write below,
> on an invisible component. Nothing read the result back — there is no other `GetMesh()`,
> and no `SkeletalMeshComponent` or `AnimInstance` anywhere in this module.

> [movement-sim task 19] Anchored on the CAPSULE, and that is a VALUE NO-OP. The inherited
> skeletal mesh this used to read was attached to the capsule at an identity relative
> transform — the base class attached it and never offset it, this constructor never moved
> it, and the spawned pawn is this C++ class rather than a Blueprint that could override it
> — so its world translation WAS the capsule's. Same sphere, same place, one fewer component.

`Tick` runs in the pre-physics group, before this frame's end of physics, so the capsule it reads is
the pose the previous frame's sync set: the render sync (§1.2; the engine's sync in the former Chaos
configuration, removed by og-session-runtime tasks 3–6). The input component's `updateGameThreadCache`, called from here,
reads the aim plane from the same pose (og-simulationscheduler-withjolt task 19).

**The humanoid's facing crosses the frame edge (og-sim-metres-yup task 8).** `buildAimDirection()` returns the aim in
og-simulation axes, and `Tick`'s fallback before the input component is bound is `simFrame::kForward`. The humanoid mesh
is UE-native data (design ruling Q6): its default forward `(0, 1, 0)` and the rotation built from it are UE-frame maths.
So `Tick` converts the aim with `ueFrame::directionToUe` (narrowed back to `glm::vec3` by `ueNative::toGlm`) before
`dMathUtil::getRotationMatrix`, and the rotation reaches the component through `ueNative::toFTransform`. In the Y-up
frame `directionToUe` maps the og aim `(x, y, z)` to Unreal's `(−z, x, y)`, exactly (a direction has no length factor),
so the rotation is computed from the Unreal-frame aim (flattened, below); before og-sim-metres-yup's flip X it was a
float-to-double copy and back. The statement sits inside this file's `OGSIM_OPTIMIZE_OFF` span.

**The facing is a yaw about Unreal +Z (og-sim-metres-yup task 26b).** `Tick` builds `ueHorizontalAim` from the
Unreal-frame aim with its Z (vertical) component set to 0, and turns the mesh toward that direction, renormalized. When
its length is not above `kMinHumanoidFacingHorizontalLength` (1e-3: an aim straight up or down, or a NaN length), the
facing stays `humanoidDefaultForward` and the rotation is the identity. `humanoidTurnAxis` (Unreal +Z) is passed as
`getRotationMatrix`'s `antiparallelAxis`, so an aim exactly opposite the default forward turns π about +Z.
- **Why.** The mouse aim carries float noise in its horizontal and its vertical component alike. At camera yaw exactly 0
  with the cursor on the character's pixel row, the aim is Unreal ≈ `(−3.0e-7, −1, 2.0e-7)`. Both residuals are the same
  size, so the shortest-arc rotation from `(0, 1, 0)` turned ≈ π about the tilted axis
  `normalize(cross((0, 1, 0), aim))` ≈ `(0.547, 0, 0.837)`, and the mesh lay on its side. The code before og-sim-metres-yup
  gave the same quaternion on that input, so the defect was older than the initiative.
- **After the flatten** the cross product is `(0, 0, −x)` for a horizontal aim `(x, y, 0)`. The axis is ±Z and the
  rotation a yaw for every aim. When `x` is 0 the cross is zero and `getRotationMatrix` returns the identity (aim along
  `(0, 1, 0)`) or the half turn about `humanoidTurnAxis` (aim along `(0, −1, 0)`).
- **Measured** by task 26b on the 274 distinct aims both clients logged in a recorded session (3,086 frames, nearly all at
  camera yaw 0): with the new code every quaternion has x = y = +0; the old code tilted 34 of them by more than 1e-3.
- **Visual only.** No code reads the mesh's rotation back, and the component has no collision.

## 12. History — removed code and orientation comments

* **Commented-out code, deleted by the task-25 conversion.** In the header's public section:
  `//UPROPERTY(Category = "Weapon", VisibleAnywhere, BlueprintReadWrite)`,
  `//UStaticMeshComponent* m_weaponVis;`, the same `UPROPERTY` line again, and
  `//TArray<USplineComponent*> splines;`. In the constructor: `//m_volume` and
  `//m_volumeAssets->emplace_back(DSphereAsset{ 1.f });`. None of them named a live symbol.
* **Orientation banners, deleted:** `// AOGBrawlerUECharacter` and `// Input` under
  `//////` rules, the bare `//` line above the net-frequency block, and the Doxygen one-liners
  `Camera boom positioning the camera behind the character`, `Follow camera`,
  `Returns CameraBoom subobject`, `Returns FollowCamera subobject`,
  `Returns InputCollection subobject`.
* **The custom-physics members, removed** (og-simulationscheduler-withjolt task 19, design D §3.5).
  The `PhysicsTick` native event and its `_Implementation`, the `OnCalculateCustomPhysics` delegate,
  `CustomPhysics` and the never-created `m_weaponConstraint` weapon-constraint property (with its
  physics-constraint include) were deleted in both physics configurations. The `PhysicsTick`
  declaration had carried `Event called every physics tick and sub-step.` and the delegate
  `Custom physics Delegate`. **Correction (R0), kept as the reason for the removal:** the delegate was
  bound in the constructor but never handed to a body (`AddCustomPhysics` is not called anywhere in the
  module), so `CustomPhysics`, and through it `PhysicsTick`, was never called. No Blueprint overrode the
  native event: the project's one Blueprint subclass, `Content/MyOGBrawlerUECharacter.uasset`, has only
  the default event-graph nodes (its strings, read 2026-10-09).
* **The flinch-freeze predicate.**
  > [movement-sim task 15] The flinch-freeze predicate is DELETED. Its only caller was `Move()`,
  > the legacy CMC path, and the flinch freeze it implemented now lives in the simulation
  > itself: `brawlerMovementSimulation::integrate` step 1 gates on `machineFreezesMovement`,
  > which reads the machine sub-simulation's own state on the sim clock instead of a
  > game-thread viz snapshot. One authority, one clock.

  Verified: `machineFreezesMovement` exists in `BrawlerMovementSimulation.h` and gates the
  movement integrate.
* **The optimize pair.**
  > [og-netcode-v2-input-relay item 77] Closes the OGSIM_OPTIMIZE_OFF opened
  > above (AOGBrawlerUECharacter ctor). The file had no closing pragma since its
  > initial commit, so the whole rest of the TU compiled unoptimized in every
  > build — closing the pair here, at true end-of-file, changes nothing (there
  > was no code after this point either), it just makes the always-off scope an
  > explicit pair instead of an implicit "off to EOF".
* "To add mapping context" sat above `BeginPlay`'s declaration, and "APawn interface" above
  `SetupPlayerInputComponent`'s.
* **The replicated colour and the possession counter, removed** (og-input-latency P7-4,
  2026-11-12). Deleted: the `BrawlerColor` property, `OnRep_BrawlerColor`, its `DOREPLIFETIME`, the
  file-scope `gNextBrawlerColorIndex`, and `PossessedBy`'s `HasAuthority()` branch, which wrote the
  colour and applied it. Guards G-08, G-14 and G-15 are retired; G-15's reason moved to G-22. The
  colour is derived from the sim id (§5).
* **The Chaos solver includes, removed** (og-session-runtime task 3, 2026-11-23). The `.cpp` included six Chaos
  headers (the physics scene, the solver base, the declarations, the rigid-body solver, the callback input and the
  marshalling manager) that no line of the file used: it builds without them in every target. The constructor's
  capsule material, its sizes and the simulating camera sphere run in every configuration, so they stay; the
  pawn had no backend arm (§9.1).

## 13. Corrections found before the move (R0), task-25 conversion, 2026-09-26

| # | claim as shipped | finding |
|---|---|---|
| C-1 | `GetSimCharacterId()` is the component's `GetUniqueID()`; "Returns 0 if the component is missing" | false since task 25 (§9) |
| C-2 | `OnRep_RingoutScore`: every `id=%u` is "the SimmableUpdateComponent's" | false since task 25 (§8) |
| C-3 | `BrawlerColor`/`RingoutScore` are "the only"/"the second" replicated state, all safe because cosmetic | three properties now; `SimCharacterIdValue` is not cosmetic (§6) |
| C-4 | couch co-op: `COND_OwnerOnly` replicates only each machine's first pawn | false: child connections count as owner; it starves other machines (§6.2) |
| C-5 | replication "marks a property dirty on ASSIGNMENT", so the unchanged-value early-out saves bandwidth | false without push model (§7) |
| C-6 | the pusher "warns about it twice and … uses the world-level `GetNetMode()` test"; the score is overwritten "by the next correction" | gated on `!runsPrediction()`; one compile-time poison; overwritten by replication, not correction (§7) |
| C-7 | `LogOGBrawler` ships at `=Warning`, so bare `[Ringout.*]` lines are invisible | the ini ships `Verbose` (§8) |
| C-8 | "See the paired comments on `StaticData::drivesBody` and `PhysicsSetup::body`" | comments converted to a `static_assert` (§1.1) |
| C-9 | `PhysicsTick`: "Event called every physics tick and sub-step" | never called: the custom-physics delegate is never registered; removed in og-simulationscheduler-withjolt task 19 (§12) |
| C-10 | `// Create a PhysicsComponent` | nothing is created (§3) |
| C-11 | `bUsePawnControlRotation = false; // Rotate the arm based on the controller` | the value says the opposite (§3) |
| C-12 | palette: "10 entries for a 6-brawler target" | every other figure is 4 (§5) |
| C-13 | "all seven pre-existing call sites across three files" | a migration-time count; 14 calls in four files today (§1) |

## 14. The solo camera: a pure orbit camera, seeded at the iso angle (og-attackstatetransition-cleanup tasks 7 and 9, 2026-10-04)

**What it is.** The solo third-person camera's logic is og-brawler's pure orbit camera,
`dAttackCameraBehaviour::integrate` in `DAttackCamera.h`. Its rules, constants and sign conventions are
in og-brawler `OGBrawler/docs/DAttackCamera-rationale.md`. This class holds the state, `m_cameraState`:
yaw, pitch in degrees below the horizon, the vertical hold-off, and (since og-ground-aligned-attacks task 21) the
frame up the yaw and pitch are measured about. It builds the input, and writes the result onto `CameraBoom`.

**Per `Tick`, in this order:**

1. `updateGameThreadCache` reads the camera rotation for camera-relative movement. That rotation is one
   frame old, because this `Tick` has not yet written the boom. Task 9 did not change this.
2. `consumeLookStick` drains the mouse look sum. It is drained even for a pawn that is never seeded, so a
   sum never carries over to a later frame.
3. The seed, once, on the first `Tick` where the pawn is locally controlled (below).
4. Only for a seeded pawn: the settings are read from the console variables (`orbitCameraSettingsFromCVars`);
   the target is `dAttackCameraBehaviour::pitchDegFromUEPitchDegrees` of the iso pitch, every frame, so a
   live og.iso.pitch change moves the target and not the seed; the ground and the target up are read (below, tasks 21
   and 21f); the input is built by og-brawler's `brawlerCameraDirector::soloCameraInput` from the raw values (guard
   G-23; the conversions are its `BrawlerCameraDirector-guards.md` G-01, this file's G-19 until og-brawler-bevy task
   48), with the iso pitch and yaw from the same `resolveIsoRotation` call;
   `dAttackCameraBehaviour::integrate` returns the next state; `applyCameraStateToBoom` writes it;
   `ASharedIsometricCameraActor::reportCameraSight` prints the sight readout if one of its inputs changed
   (below, og-ground-aligned-attacks task 17).

**The input.**

* `lookHeld` is `getBlockLook`, look mode. Since og-attackstatetransition-cleanup task 12 look mode is a
  toggle (user decision): 5 or gamepad Y flips it once per press, and each pawn starts with it off. It was
  held (Left Alt / LT) before. The same state hides the cursor and switches off cursor aim
  (`updateGameThreadCache`), so with look mode off the mouse aims and does not turn the camera. In
  AimRelative, look mode also makes the aim the camera forward (og-brawler
  `DAttackMachineSimulationRuntimeTweakables-rationale.md` §9).
* The mouse value is the Look action sum since the previous `Tick`. Since task 9 `onLook` adds (`+=`)
  instead of overwriting: the value is a displacement, so every evaluation between two `Tick`s must count.
  With one evaluation per frame, the normal case, nothing changes.
* The stick is `getAimStick`, the scheme-routed aim stick (user decision): the right stick, or the left
  stick in AimRelativeSwapped. Its Y is negated, inside `soloCameraInput` (og-brawler `BrawlerCameraDirector-guards.md`
  G-01); this file passes it raw (G-23).
* The target up (og-ground-aligned-attacks task 21, user request 2026-11-01: look mode corrects its 60° against the
  slope's normal up to 30°, toward world up on steeper ground and in the air). `BrawlerSimulatable->vizGround()`
  reads the guard body's up and the support flag from this character's visualization snapshot
  (`OGBrawlerSimulatableComponent-rationale.md` §20). The up is converted with `ueFrame::directionToUe` (exact) and
  `ueNative::toGlm`, and `dAttackCameraBehaviour::cameraTargetUp` applies the camera's cut-off (30° + 0.1°) and its
  airborne rule; an empty read (no manager, not registered yet) gives world up, `dAttackCameraBehaviour::kCameraUp`.
  On flat ground the target is world up exactly, so the camera stays on its branch from before task 21. The camera
  then follows it only through the look-mode pull, and returns to world up when look mode is turned off (og-brawler
  `DAttackCamera-rationale.md` §18). With look mode off the same target up also turns the camera to face up a followed
  slope of 15° or more (task 21c, the user's request at G7; og-brawler §20), once that slope has held steady for
  og.cam.slopeYawDwellSec (task 21d: the guard body's up follows each tick's ground face, so at a crease or a rim it
  can change from tick to tick, which made the turn twitch). Since task 21e the turn aims at the heading that wait
  started on, not at each tick's, and it eases in and out (the user's G7 re-check: a twitch on the hull's edge facets
  at the slope-to-flat crease, and a snap when a small offset was closed at the full rate).
* The ground and the iso yaw (og-ground-aligned-attacks task 21f, user request 2026-11-11: with look mode off the camera
  turns to the shared iso camera's yaw on ground under 15°). The target up cannot tell flat ground from the air or
  steep ground, since `cameraTargetUp` gives world up for all three, so the input also carries the converted guard-body
  up itself (`groundUp`; world up for an empty read), the support flag (`groundSupported`; false for an empty read) and
  `isoYawDeg`. The target up is now `cameraTargetUp(groundUp, groundSupported)`, which gives the same bits as before for
  all three reads: an empty read is unsupported, so it is world up. `isoYawDeg` is
  `dAttackCameraBehaviour::yawDegFromUEYawDegrees` of the yaw of the same `resolveIsoRotation()` the target pitch reads,
  the conversion `seedFromUERotation` makes for the seed (below), so a camera seeded at the iso rotation is already at
  that goal and does not turn at spawn; a live og.iso.yaw change moves the goal. The og-brawler rule is §20 of
  `DAttackCamera-rationale.md`: supported ground under 15° turns to the iso yaw after the same dwell and with the same
  easing, 15° to 30.1° turns up the slope as before, and the air and steeper ground hold. On this level the iso yaw (0°,
  Unreal +X) is the 30° faces' up-slope heading, so crossing the crease between them does not move the camera.

**The boom.** The constructor calls `SetUsingAbsoluteRotation(true)`. `applyCameraStateToBoom` takes the boom values
from og-brawler's `brawlerCameraDirector::soloBoom` (since og-brawler-bevy task 48; the same calls in the same
order) and writes `SetWorldRotation(FRotator(-view.pitchDeg, view.yawDeg, 0))` with
`view = dAttackCameraBehaviour::worldView(m_cameraState, settings)` and `TargetArmLength` from
`dAttackCameraBehaviour::boomLength`. While the frame up is world up, `worldView` returns the state's yaw and pitch with
the same bits, so that is the rotator written before og-ground-aligned-attacks task 21. On a followed slope (task 21b)
the yaw is still the state's yaw, and the pitch moves by the ground's rise along the view, inside og.cam.slopePitchMin
and og.cam.slopePitchMax, with no roll (og-brawler `DAttackCamera-rationale.md` §19; task 21 orbited about the frame up,
§18). The boom length and the field of view still read the state's pitch. Camera-relative movement and the aim
fallbacks read the rendered camera's forward flattened to the ground (`UOGBrawlerInputCollectionComponent`'s camera
forward), which is the world yaw: since task 21b they follow the player's heading on a slope too, without task 21's bend
toward the fall line. The mouse aim deprojects the cursor through the rendered camera, and is read only with look mode
off. With look mode off on a followed slope of 15° or more the camera turns, eased, to face up the slope once the slope
has held steady for og.cam.slopeYawDwellSec (tasks 21c, 21d and 21e), and on supported ground under 15° to the iso yaw
(task 21f), so while it
turns, a held camera-relative move direction and the world point under a still cursor turn with it.

* **Why absolute rotation.** The state is in world space. With absolute rotation the boom's rotation IS
  the state, whatever the actor's rotation (for example a spawn yaw from a player start), so the seed needs
  no actor-rotation inverse (task 7's seed had one). It is not a guard: the capsule's rotation is locked
  (`kCharacterCapsuleBody`, `lockRotation`), and `SetWorldRotation` converts to a relative rotation on
  every write, so with the call removed nothing would change on screen today.
* **The minus on the pitch.** The state's pitch is positive below the horizon; the engine's pitch is
  positive up. `DAttackCamera.UnrealIsoRotatorSeedReadsAsTheTargetPitch` builds the same rotator from a
  seeded state and checks it against the iso rotator, with the engine's own math. Dropping the minus would
  put the camera under the floor on the first frame, which no one can miss, so it has no guard.
* **The length.** `dAttackCameraBehaviour::boomLength` is the one definition of the curve: full length at
  or past the target pitch. The constructor default is `dAttackCameraBehaviour::kBoomLengthAtTargetPitch`.
  G-18 (task 7's mirrored 900) retired with the mirror. Since og-ground-aligned-attacks task 15 (user
  request 2026-10-29: the camera further back) the two lengths are settings, tunable live as
  og.cam.boomTarget and og.cam.boomHorizon: 2500 at the target pitch and 550 at the horizon by default
  since og-ground-aligned-attacks task 18 (the user's tuned boom; 1200 and 550 from task 15, 900 and 400
  before).

**The field of view (og-ground-aligned-attacks tasks 15 and 18).** `applyCameraStateToBoom` also writes the follow
camera's `FieldOfView`, on the seed and on every `Tick`. Since task 18 the angle follows the pitch like
the boom: `dAttackCameraBehaviour::fovAtPitch` blends from og.cam.fov (40° by default, the user's tuned
value; 58.72° from task 15) at or past the target pitch to og.cam.fovHorizon (58° by default) at the
horizon, linearly, with the boom's own factor (og-brawler `DAttackCamera-rationale.md` §17). Both angles
span the og.cam.fovAxis axis, by default the shorter screen axis, and `dAttackCameraBehaviour::horizontalFovDeg`
converts the blended angle with the viewport's aspect (`ASharedIsometricCameraActor::viewportAspectRatio`) into a
horizontal field of view. The constructor makes the engine render `FieldOfView` as exactly that, the
horizontal angle at every aspect, by setting the follow camera's aspect-ratio axis override to
MaintainXFOV. Without it the local player's default applies, MaintainYFOV (Engine/Config/BaseEngine.ini,
section /Script/Engine.LocalPlayer), and the engine's projection (CalculateProjectionMatrixGivenViewRectangle
in Engine/Source/Runtime/Engine/Private/Camera/CameraStackTypes.cpp) keeps the vertical angle that
`FieldOfView` gives at the component's reference aspect of 1.777778, so only a 16:9 window would render the
converted angle. That is how this camera rendered before task 15: a fixed vertical angle, 90° horizontal
only on 16:9. On 16:9 task 15's default of 58.72° rendered the old 90° horizontal within 0.006° (90.0053°);
task 18's 40° renders 65.8° at the target pitch and its 58° renders 89.2° at the horizon. A wider window
shows more to the sides at the same height, and a portrait one more above and below. og.cam.fovAxis 0 puts
og.cam.fov on the horizontal axis at every aspect: on 16:9 that is the camera before task 15, off 16:9 it
is not (that camera kept the vertical angle). The aspect is the whole game viewport's, so split-screen
local players get the window's aspect, not their own view's. The write is skipped while the value is
unchanged, so a resized window takes effect on the next frame.

**The seed.** `seedCameraBoomAtIsoRotation` reads the iso rotation from `ASharedIsometricCameraActor::resolveIsoRotation`
(the og.iso.pitch / og.iso.yaw console variables when non-zero, else the iso actor's class defaults,
pitch −60°, yaw 0°, og-brawler's `brawlerCameraDirector::kIsoPitchDeg` / `kIsoYawDeg`), sets the state with
`dAttackCameraBehaviour::seedFromUERotation` through `brawlerCameraDirector::soloSeed` (whose yaw is
`dAttackCameraBehaviour::yawDegFromUEYawDegrees`, the conversion `Tick` also gives `isoYawDeg`), sets `m_cameraBoomSeeded`
and writes the boom at once. The seed's frame up is world up, so a seed and a re-seed (below) start level. The seed clamps the pitch into og.cam.pitchMin / og.cam.pitchMax, so an iso
pitch outside the limits starts the camera at the nearest limit.

Measured on 2026-10-04 (headless standalone run of the ThirdPersonMap, boom properties printed at frame
60): the defaults give a boom world rotation of (pitch −60, yaw 0) and a length of 900. With og.iso.yaw 45,
og.iso.pitch −45 and og.cam.pitchMin 50 it is (−50, 45) and 900. The absolute-rotation flag reads `True`.
(That run predates og-ground-aligned-attacks task 15; the default full length is now 2500, since its task 18.)

**Why a one-shot flag in `Tick`, and not `PossessedBy` or `OnRep_Controller`.** `PossessedBy` runs only
on the server, and `OnRep_Controller` only on a client, and §10 records that a mid-game couch player's
hooks fire in a different order from the first player's. One check in `Tick`, gated on the pawn being
locally controlled, covers standalone, the listen-server host, a remote client and every couch player
from one site. It waits until the controller has replicated, and it runs just before the per-frame
write, so the seeded pose is on screen in the same frame. A pawn that is never locally controlled is
never seeded: its camera is never a view target.

**Order inside `Tick`.** The seed runs before `integrate` and before the boom write. If it ran after
them, one frame would show the unseeded pose. This is an ordering fence, so it has no tag.

**Re-seed on iso → solo (user decision, task 9).** While two or more local brawlers play, the shared iso
camera is the view target, and the pawn's camera still integrates (invisibly) whenever look mode (BlockLook) is on.
When the game returns to one local brawler, `AOGBrawlerPlayerController::refreshViewTarget` re-runs
`seedCameraBoomAtIsoRotation` before it blends to the pawn, so the solo camera comes back at the iso
angle. It re-seeds only on that transition: the desired target is the pawn, the current view target
(`GetViewTarget`) is the shared camera, and no blend to the pawn is already pending (`PendingViewTarget`).
So a refresh of a view that is already solo keeps the player's angle, and a second refresh during the
blend does not re-seed again (the engine also ignores the repeated `SetViewTargetWithBlend`). One case is
not re-seeded: a blend from the pawn to the iso camera that is interrupted before it finishes. The current
view target is then still the pawn, whose angle was still on screen.

**Console variables (tasks 9 and 10; og-ground-aligned-attacks task 15 added og.cam.boomTarget to og.cam.fovAxis, task 18 og.cam.fovHorizon, task 21 og.cam.returnDegPerSec, task 21b og.cam.slopePitchMin and og.cam.slopePitchMax, task 21c og.cam.slopeYawDegPerSec, task 21d og.cam.slopeYawDwellSec, task 21e og.cam.slopeYawEaseSec and og.cam.slopeYawAccelDegPerSec2).** Read every `Tick` into the settings. Local presentation only: nothing
reaches the simulation or the wire.

| variable | default | effect |
|---|---|---|
| og.cam.mouseSens | 1 | multiplies mouse look |
| og.cam.stickSens | 1 | multiplies stick look |
| og.cam.invertMouseX | 0 | 1 = mouse right turns the view left (the camera before task 8) |
| og.cam.invertMouseY | 0 | 1 = mouse up looks down |
| og.cam.invertStickY | 0 | 1 = stick up looks down |
| og.cam.pitchMin | 10 | smallest pitch below the horizon, in degrees |
| og.cam.pitchMax | 80 | largest pitch below the horizon, in degrees |
| og.cam.slopePitchMin | 35 | on a followed slope, the smallest world pitch the ground's rise along the view lowers the pitch to; a pitch already below it is kept (task 21b) |
| og.cam.slopePitchMax | 75 | on a followed slope, the largest world pitch the ground's fall along the view raises the pitch to; a pitch already above it is kept (task 21b) |
| og.cam.pullEFoldDeg | 20 | degrees of yaw per e-fold of the pull toward the iso pitch; smaller is stronger (task 10) |
| og.cam.pullMaxDegPerSec | 240 | fastest the pull may move the pitch, in degrees per second; 0 = no pull (task 10) |
| og.cam.pullHoldoffSec | 0 | seconds the pull pauses after a deliberate vertical look; 0 = no pause, also none during vertical look (task 10; task 8 used 0.6) |
| og.cam.pullDominanceRatio | 0 | weakens the pull on diagonal look; 0 = full pull on any diagonal, 2 = none past about 27° off horizontal (task 10; task 8 used 2) |
| og.cam.boomTarget | 2500 | boom length in cm at or past the target pitch; 0 or below = the default (1200 from task 15, 900 before) |
| og.cam.boomHorizon | 550 | boom length in cm at the horizon; 0 or below = the default (was 400 before task 15) |
| og.cam.fov | 40 | field of view in degrees on the og.cam.fovAxis axis at or past the target pitch; 0 or below = the default (58.72 from task 15, the old 90° horizontal on 16:9 on the shorter axis) |
| og.cam.fovAxis | 1 | the screen axis og.cam.fov and og.cam.fovHorizon span: 0 (or below) = horizontal at every aspect, 1 (or above) = the shorter axis |
| og.cam.fovHorizon | 58 | field of view in degrees on the og.cam.fovAxis axis at the horizon; the angle blends linearly to it from og.cam.fov, like the boom; 0 or below = the default; equal to og.cam.fov = a constant field of view (task 18) |
| og.cam.returnDegPerSec | 90 | with look mode off, the degrees per second at which the camera returns to world up and the iso pitch (the yaw stays, except as og.cam.slopeYawDegPerSec turns it); 0 or below = it holds still, the camera before task 21 (task 21) |
| og.cam.slopeYawDegPerSec | 90 | with look mode off on a followed slope of 15° to 30.1°, the degrees per second at which the camera turns to face up the slope, and since task 21f on supported ground under 15° to the iso yaw (the heading stays in the air and on steeper ground); 0 or below = it keeps its heading (task 21c) |
| og.cam.slopeYawDwellSec | 0.2 | with look mode off, the seconds the ground under the brawler must hold steady (its goal, the up-slope heading or since task 21f the iso yaw, within 10° of the one the wait started on) before og.cam.slopeYawDegPerSec turns the camera; an airborne tick, ground past 30.1°, or a goal more than 10° off starts the wait again (before task 21f a flat tick did too); 0 or below = it turns from the first frame with a goal, on a slope the camera of task 21c (task 21d) |
| og.cam.slopeYawEaseSec | 0.3 | with look mode off, the slope turn's (and since task 21f the iso-yaw turn's) ease-out time constant in seconds: its speed is at most the remaining angle closed at this time constant, up to og.cam.slopeYawDegPerSec, so it slows over the last degrees and takes the goal exactly within 0.01°; 0 or below = no ease-out (task 21e) |
| og.cam.slopeYawAccelDegPerSec2 | 360 | with look mode off, the degrees per second squared by which the slope turn (and since task 21f the iso-yaw turn) speeds up from rest; 0 or below = it starts at full speed; with og.cam.slopeYawEaseSec 0 too, the constant-rate turn of task 21d, aimed at the heading the wait started on (task 21e) |

The defaults of the last eighteen are the og-brawler constants, not copies. The orbit camera sanitizes the
four pull values (og-brawler `DAttackCamera-rationale.md` §13): an e-fold below 1 is raised to 1, a
negative cap means no pull, and a negative hold-off or ratio means off. The user ruled (task 10) that the
pull is strong and never switched off by default, and kept the hold-off and the dominance weight as
switches to try again. The pitch limits are sanitized into
[1°, 89°], and so are the slope pitch limits, with a minimum above the maximum taking the maximum. A slope turn rate
of 0 or below holds the yaw, a slope dwell of 0 or below starts the turn on the first slope frame, and a slope ease or
acceleration of 0 or below (or NaN) switches that part of the easing off. og.cam.invertMouseX is applied in this file, to the consumed mouse x, because the
og-brawler settings have no mouse-X invert.

**Directions compared with the camera before task 8.** Mouse right now turns right (before: left;
og.cam.invertMouseX 1 restores it). Mouse up looks up, and stick right turns right, as before.
Stick up looks up. The camera before task 8 read the stick with `+y` = pitch down, and this component
stores stick up as −Y, so it also looked up on stick up: the stick's pitch direction did NOT change, and
og.cam.invertStickY 1 gives the inverted direction, not the old one (og-brawler
`DAttackCamera-rationale.md` §3 records the same). That holds whatever sign the engine reports, because
the old and new cameras read the same stored value. ⚠ For the right stick, "up is −Y in storage" rests on
the comment in `onAim` and on the schemes that work today (AimRelativeSwapped adds the right stick to WASD, which is stored as up −Y). The engine's
XInput and GameInput backends report stick up as positive, and the Aim mapping has no modifier, so the
direction is a PIE check.

**What did not change.** The legacy input scales, the control rotation and `bUsePawnControlRotation`
(`false`) are untouched: the camera does not go through the controller. Camera-relative movement reads the
camera one frame old, as before. A faster yaw now turns the move basis faster while moving, but there is
no wire change. Since og-ground-aligned-attacks task 17 the iso camera matches this camera's field of view
and distance, not the other way round (below).

**The iso camera matches this camera, and the sight readout (og-ground-aligned-attacks task 17, user
request 2026-10-30).** The user tunes only this camera's boom and field of view, and the shared iso camera
follows: a group of local players sees, around its outermost players, what one player sees around
themselves. The rules and the math are og-brawler's (`DAttackCamera-rationale.md` §16,
`dAttackCameraBehaviour::resolveIsoFraming`); this file's part is the one accessor.

* `orbitCameraSettingsFromCVars` is a public static member, the one place the og.cam.* console variables
  become an `OrbitCameraSettings`. This class's `Tick` and seed call it, and so do the iso actor's `Tick`
  and its readout (`ASharedIsometricCameraActor::reportCameraSight`), so the two cameras cannot read the
  solo settings differently. Before task 17 it was a function local to this file.
* og.iso.matchSolo (an int console variable on the iso actor, default 1; 0 = the iso camera's own settings
  from task 15): with 1 the iso camera renders this camera's field of view on its axis (og.cam.fov /
  og.cam.fovAxis) and pads the group by what this camera sees around its player at og.cam.boomTarget,
  half-width `boom × tan(h / 2)` and half-height `boom × tan(v / 2)` at the live aspect. One local player
  is then framed from the boom, the same view as this camera at the target pitch; a group is framed so its
  outermost players keep that reach. og.iso.fov, og.iso.fovAxis, og.iso.marginHCm, og.iso.marginVCm and
  og.iso.minDistance are ignored in that mode, og.iso.maxDistance still applies. Both cameras read the
  console variables every frame, so og.cam.boomTarget and og.cam.fov move both live. The iso camera looks
  at the target pitch, so it uses og.cam.fov and og.cam.boomTarget and never the horizon values
  (og.cam.fovHorizon, og.cam.boomHorizon; task 18).
* The readout is a `[Camera.sight]` line on LogOGBrawler at Warning (shown at the default verbosity):
  `boomM`, `soloFovHDeg`, `soloFovVDeg`, `soloFovHorizonHDeg` (task 18: og.cam.fovHorizon as the
  horizontal angle at the live aspect), `aspect`, `reachHM`, `reachVM`, `matchSolo`, `isoFovHDeg`,
  `marginHM`, `marginVM`, `players`, `groupHalfHM`, `groupHalfVM`, `isoDistM` (lengths in metres). The
  group is the one the shared camera framed last; with no live shared camera it is empty (`players=0`) and
  `isoDistM` is the distance the iso camera would use for one player. This class's `Tick` and the iso
  actor's `Tick` call it every frame, and it prints (`trigger=change`) only when one of its inputs differs
  from the last print: the solo boom, field of view, axis and horizon field of view, og.iso.matchSolo, the iso actor's own
  settings, or the viewport aspect. A moving group changes only the printed distance, so it does not print
  every frame. The console command og.cam.printSight prints the line on demand (`trigger=command`). The
  per-frame calls print nothing in a process that never renders (the engine's CanEverRender, false with
  -nullrhi), so the headless harness clients, which run -nullrhi, gain no log tag.
* Measured 2026-10-30 (standalone `-game`, ThirdPersonMap with OGBrawlerUEGameMode, 1280×720 offscreen,
  `og.cam.boomTarget 1500` and a second local player from the command line, 40 s): exactly one line,
  `trigger=change boomM=15.000 soloFovHDeg=90.005 soloFovVDeg=58.720 aspect=1.7778 reachHM=15.001
  reachVM=8.438 matchSolo=1 isoFovHDeg=90.005 marginHM=15.001 marginVM=8.438 players=2 groupHalfHM=2.254
  groupHalfVM=1.589 isoDistM=17.824`. With -nullrhi and og.cam.printSight, only the `trigger=command` line
  (aspect 1, no viewport). With task 18's defaults (same run shape, no cvar set): `trigger=change
  boomM=25.000 soloFovHDeg=65.810 soloFovVDeg=40.000 soloFovHorizonHDeg=89.160 aspect=1.7778 reachHM=16.176
  reachVM=9.099 matchSolo=1 isoFovHDeg=65.810 marginHM=16.176 marginVM=9.099 players=2 groupHalfHM=2.254
  groupHalfVM=1.589 isoDistM=29.365`.

**Pawns that are never seeded** skip the camera block, so their boom keeps the constructor defaults
(absolute rotation zero, length `dAttackCameraBehaviour::kBoomLengthAtTargetPitch`, 2500 since og-ground-aligned-attacks
task 18, and the engine's default 90° field of view). Before task 9 their unseeded state was written every frame (an
identity relative rotation and a length of 0). Neither is ever a view target. The input component's
follow-camera fallback is used only by a pawn without a player controller, and that pawn builds no input
(`buildPlayerInput` returns the zero input when there is no input component).

**The iso actor reads its own instance.** The iso actor's `Tick` calls `resolveIsoRotation(this)`, so
editing its properties on the placed instance in the details panel still moves the iso camera. The solo
camera reads the class defaults. They agree in play: `findOrSpawnSharedCamera` spawns the actor from the
class, and on 2026-10-04 no map or Blueprint in Content referenced the class.

**History.** Before task 7 the camera state started with an identity boom rotation and a length of 0, so a
single local brawler's camera sat level at arm length 0 until the first look input; a look PID then drove
the pitch to a literal 0.8 rad (about 46°). Task 7 seeded the boom at the iso rotation (relative to the
actor, with a mirrored length of 900, G-18) and made the PID target the iso pitch. Task 8 replaced the PID
camera with the orbit camera in og-brawler (the PID was unstable above about 98.5 fps), which broke this
file's build on purpose. Task 9 wired it in, as described above.

## 15. The NetSync sibling: `SimulatableNetSync`, and the bind (og-ue-simulationcomponentandmanagersplit task 20a, 2026-10-21)

> **History.** og-input-latency task P5-8 deleted the subobject, its pointer, its creation and the bind in
> `PostInitializeComponents`, and retired the bind's guard G-21, together with the sibling's class. Since task P5-7 the
> character's sim traffic rides og-net, through its og-sim-net channel, so the sibling carried nothing. The character has no
> replicated component since: `OGBrawler.Replication.CharacterReplicatedComponents` (`BrawlerReplicatedComponentsTest.cpp`)
> expects the empty list `{}`. P5-8's builds and earlier ones differ in the pawn's replicated layout (one default subobject
> and one property fewer). The text below describes the sibling as it stood until P5-8.

The constructor creates a second simulation component, **before** `BrawlerSimulatable`:
`SimulatableNetSync = CreateDefaultSubobject<USimulatableNetSyncComponent>(TEXT("SimulatableNetSync"))`, held by a
`UPROPERTY(VisibleAnywhere)` pointer (ruling Q12 named both). `USimulatableNetSyncComponent` lives in OGSimulationUnreal
and carries the character's reflected wire surface — the replicated correction-state buffer, its notification and the
client→server input RPC — which `UOGBrawlerSimulatableComponent` carried until this task (`SimulatableNetSyncComponent-rationale.md`;
`OGBrawlerSimulatableComponent-rationale.md` §16). The brawler component no longer replicates, so the sibling is the
character's one replicated component; the automation test `OGBrawler.Replication.CharacterReplicatedComponents`
(`BrawlerReplicatedComponentsTest.cpp`) lists the default object's replicated components and expects exactly it. The
type reaches this file through `OGBrawlerSimulatableComponent.h`, which includes the sibling's header for its forwarders.

**The bind is the last statement of `PostInitializeComponents`**: `BrawlerSimulatable->bindNetSync(*SimulatableNetSync)`
attaches the brawler component to the sibling as its `ISimulatableOwnerBinding`. It sits after the capsule's
phys-material override and the mesh rebuild, so the override stays the first statement after `Super` (G-17); none of
the three touches replication, and all of them run before any notification can arrive. **It must not move into a
`BeginPlay`** (G-21): on an Iris client the initial state's notifications fire between `PostInitializeComponents` and
`BeginPlay` (`SimulatableNetSyncComponent-rationale.md` §3). The unbind is the brawler component's, in its `EndPlay`.

**The subobject name is part of the wire.** Clients and server match the replicated default subobject by its stable name,
so `SimulatableNetSync` is no more free to change than a property name; a build with a different name does not
interoperate. Builds from before this task do not interoperate with builds after it either
(`SimulatableNetSyncComponent-rationale.md` §6).

## 16. The presentation recorder's camera records (og-brawler-bevy task 62, 2026-12-02)

With `og.test.presentationRecord` set (`PresentationRecorderUImpl-rationale.md`), the solo camera writes three records,
each through a file-local helper (`recordSoloCameraSeed`, `recordSoloCameraIntegrate`, `recordSoloCameraBoom`), with
the owner `toStorageKey(GetSimCharacterId())` and `PrimaryActorTick`'s actual tick group:

- **`CS`, the seed** (§14), after `seedFromUERotation`: the iso rotation as resolved, the settings and the seeded state.
- **`CI`, the step**, after `integrate` and before the boom is applied: `DeltaSeconds`, the raw look units, the
  invert-X flag, the raw aim stick, the block-look flag, the ground as the simulatable reported it (its sim-axes up and
  whether it was supported) and as converted to Unreal axes, the iso rotation, the settings, the `OrbitCameraInput`
  built from them, and the state before and after. The replay rebuilds the input from the raw values with
  `brawlerCameraDirector::soloCameraInput` (this file's arithmetic until og-brawler-bevy task 48) and checks the
  recorded input, then re-runs `integrate`.
- **`CB`, the boom**, at the end of `applyCameraStateToBoom`: the target pitch, the viewport aspect, the settings and
  state it used, the boom rotation, the arm length, and the camera's FOV before, as computed and after.

To record the boom rotation and the aspect, `applyCameraStateToBoom` names them (`boomRotation`, `aspect`) instead of
building them inside the calls; the values and the calls are the same. Since og-brawler-bevy task 48 the aspect is
read before `soloBoom` (it needs it), a pure read of the viewport, four statements earlier. The state before `integrate` and the FOV before
the boom are copied into `recordedBefore` and `recordedFovBefore` under `#if OG_PRESENTATION_RECORDER`.

`Tick` also runs the input script (`tickInputScript`) for the first player controller's character once it is seeded;
with `og.test.presentationInputScript` empty that call returns at once.

**Humanoid facing is not recorded.** The humanoid mesh's rotation at the end of `Tick` is presentation too, but task 62's
brief lists the cameras, the visualization seam and the HUD; it is left for a later task.
