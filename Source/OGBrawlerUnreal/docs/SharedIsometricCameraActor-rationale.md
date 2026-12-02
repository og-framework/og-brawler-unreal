<!-- SPDX-License-Identifier: BUSL-1.1 -->
<!-- lint-external-ref: FRotator::Equals -- Unreal Engine 5.6 method (Math/Rotator.h), outside every scan root -->
# The shared isometric camera actor — rationale

`ASharedIsometricCameraActor` (`Source/OGBrawlerUnreal/SharedIsometricCameraActor.h` and `.cpp`) is the camera a client views
through while it has two or more local brawlers: a perspective camera at a fixed isometric rotation that frames every
locally controlled brawler. Its prohibitions are in `SharedIsometricCameraActor-guards.md`. The file was converted to
the comment rule by og-brawler-bevy task 48 (2026-12-02); §6 lists every comment it replaced and where its content went.

## 1. Who creates it and what it frames

The player controller spawns it the first time it wants the shared view (`computeDesiredViewTarget` with two or more
local brawlers: `findOrSpawnSharedCamera`, then `setOwningWorld`). It is kept afterwards and ticks every frame. Every
local controller of a client sets the same camera and the same world, so the last write wins and is the same value; the
world is held weakly, so a controller's end of play leaves no dangling pointer. `Tick` frames the locally controlled
`AOGBrawlerUECharacter`s of that world and does nothing before a world is set.

## 2. The settings and their console variables

Each `og.iso.*` console variable overrides one actor property. For the rotation, a value that is not nearly zero
(`FMath::IsNearlyZero`) overrides; for the FOV, the distances, the margins and the follow, a value above zero overrides;
0 (the default) means "use the property". Two are not overrides: `og.iso.fovAxis` is read directly (0 is a real
choice, horizontal at every aspect; default the shorter axis, `dAttackCameraBehaviour::kFovAxis`), and
`og.iso.matchSolo` switches the matching (default 1, og-brawler's `brawlerCameraDirector::kIsoMatchSolo`).

The property defaults are og-brawler's `brawlerCameraDirector::kIso*` constants (since task 48), the same values the
camera director's `Settings` uses, so Unreal and Bevy cannot drift:

* **Rotation** pitch −60°, yaw 0°. `resolveIsoRotation(source)` resolves it for `Tick` (`this`) and for the solo camera's
  seed and target (a null `source` reads the class default object, so the solo camera starts at the iso angle with no
  iso actor in the world).
* **FOV** 11.33° on the og.iso.fovAxis axis (default the shorter screen axis): 20.0025° horizontal on 16:9, the old
  fixed 20°; a wider screen shows more to the sides, a portrait one more above and below. A narrow (telephoto) FOV
  compresses perspective toward an orthographic look while keeping depth cues; wider values make stick aim to screen
  direction increasingly unintuitive at the edges.
* **Distance** 2000–25000 cm.
* **Margins** 400 cm horizontal, 300 cm vertical: padding added to the brawler box's half-extents on screen, not to the
  distance, so the breathing room around the outermost brawlers is the same at any FOV and distance (world cm at the
  camera plane). Until og-ground-aligned-attacks task 15 one 800 cm margin padded both.
* **Follow** start 100 cm, stop 10 cm, lerp speed 6 (§4).

With `og.iso.matchSolo` 1 the FOV, the FOV axis and the margins come from the solo camera, and the minimum distance is
0 (`dAttackCameraBehaviour::resolveIsoFraming`); the maximum distance still applies. `resolveIsoFramingSettings(source)`
is the own settings before the matching, for `Tick` and the readout.

## 3. A frame (`Tick`)

1. The follow settings resolve (§2) and the viewport aspect is read (`viewportAspectRatio`: the whole game viewport's
   width over height, 1 with no viewport; split-screen players would get the window's aspect, not their view's). Every
   tick, so a resized window re-frames and re-converts the FOV at once.
2. The lens: og-brawler's `brawlerCameraDirector::sharedLens` resolves the framing (the own settings, or with matchSolo
   the solo camera's FOV and margins equal to what the solo camera sees around its player at og.cam.boomTarget, so one
   local player is framed from the solo boom and every outermost player of a group keeps that reach;
   `DAttackCameraMatchSoloTest.cpp`) and converts its FOV to the horizontal FOV this camera renders (guard G-01). The
   camera's `FieldOfView` is written when it differs by more than `FMath::IsNearlyEqual`'s tolerance, so console and
   property edits take effect at once.
3. The rotation: `resolveIsoRotation(this)` is applied when the actor's rotation differs by more than 0.01°
   (`FRotator::Equals`), so og.iso.pitch / og.iso.yaw edits take effect at runtime.
4. The group: the locations of the locally controlled brawlers. With none, the readout's group is cleared and the frame
   ends.
5. The framing and the follow: og-brawler's `brawlerCameraDirector::frameGroup`, instantiated with Unreal's math policy
   (`CameraMathUImpl.h`), given the actor's quaternion, forward and location (§4). If the follow step is tracking, the
   actor moves to its position.

The task-62 recorder records the inputs and the values of steps 1–5 (`presentationRecord::SharedCamera`), and
og-brawler-tests' `PresentationReplayTest.cpp` replays them through the same og-brawler functions at 0 ulp.

## 4. The group framing (moved to og-brawler by task 48)

The block moved verbatim into `brawlerCameraDirector::frameGroup` (og-brawler `BrawlerCameraDirector-rationale.md` §3).
Its comments, verified and kept here:

* **The on-screen size.** The box of the brawler positions is rotated into camera-local space (yaw, pitch and roll) by
  the inverse camera rotation, so its extents along Y (camera right) and Z (camera up) are its on-screen horizontal and
  vertical sizes. Unreal's camera convention: actor +X forward, +Y right, +Z up.
* **The distance** fits the box padded by the margins at the FOV Unreal renders, clamped to the framing's minimum and
  maximum distance (`dAttackCameraBehaviour::isoFramingDistance`, `DAttackCameraFramingTest.cpp`). With og.iso.fovAxis 0
  and equal margins it is the pre-task-15 formula bit for bit; the render is not, because before task 15 the camera had
  no aspect-axis override, rendered a fixed vertical FOV, and only 16:9 matched.
* **The target** is the box centre moved back along the camera forward by the distance, so the box's centre is on the
  optical axis.
* **The follow** has hysteresis: it starts once the error exceeds the start threshold (100 cm), keeps following until
  within the stop threshold (10 cm), then holds. With perspective a zoom is the camera moving along its forward axis, so
  one follow state handles both pan and depth. The step is `FMath::VInterpTo`'s, transcribed engine-free as
  `dAttackCameraBehaviour::followStep` (`DAttackCameraFollowTest.cpp`). A stop threshold at or above the start was the
  single deadzone before og-ground-aligned-attacks task 16, and it made a steadily moving target stop and go: at a
  steady follow the error before each step is v / lerp speed (95 cm at 5.7 m/s), just inside the 100 cm start, so the
  camera stopped, fell behind past 100 cm, jumped, and stopped again. `m_followTracking` carries the follow state from
  tick to tick.

## 5. The [Camera.sight] readout

`reportCameraSight` prints one `[Camera.sight]` line (LogOGBrawler, Warning): the solo boom and FOV at the target pitch,
the solo FOV at the horizon (og.cam.fovHorizon), the solo reach, og.iso.matchSolo, the iso margins and FOV in use, and
the iso distance for the group this camera framed last (its half-extents and player count, kept in file statics while
the camera is alive; with no live camera the group is empty and the distance is the one for a single player). The
per-tick calls (from this actor and from the solo camera's `Tick`) print only when an input changed since the last
print (the solo boom, FOV, FOV axis and horizon FOV, matchSolo, the iso settings, the aspect), never because the group
moved, and only in a process that can render, so the headless harness clients (`-nullrhi`) never print it. The
console command `og.cam.printSight` always prints. The solo settings come from the character's accessor (guard G-02).

The constructor sets the 16:9 FOV of the default settings (the solo camera's with matchSolo on, else this actor's) and
the default rotation until the first `Tick` resolves them.

## 6. The comments this conversion replaced

| Was (file:line before task 48) | Now |
|---|---|
| `.cpp` 17–18, 172, 196, 276: "CVar overrides when non-zero, else the actor UPROPERTY" | §2. Corrected: the rotation overrides when not nearly zero, the others when above zero; og.iso.fovAxis and og.iso.matchSolo are not overrides |
| `.cpp` 26, 31: og.iso.fovAxis and og.iso.matchSolo are not "0 = default" | §2 |
| `.cpp` 34–36, 42–44, 214–216, 231–232: the readout's statics and print rule | §5 |
| `.cpp` 148–149: the constructor FOV | §5 |
| `.cpp` 153–160: the MaintainXFOV override | guard G-01 |
| `.cpp` 220–221: the solo settings accessor | guard G-02 |
| `.cpp` 281–282, 285–291, 296–299, 306, 314: the steps of `Tick` | §3 |
| `.cpp` 355–358, 375–382, 385–386, 390–395 (removed by task 48's step (a) with the code) | §4 |
| `.h` 20–24: `setOwningWorld` | §1. Corrected: it is called from `computeDesiredViewTarget` (which `refreshViewTarget` calls), not from `refreshViewTarget` itself |
| `.h` 27–31, 42–46, 50–53: the resolve functions and `matchesSoloCamera` | §2 |
| `.h` 34–39: `viewportAspectRatio` | §3 step 1 |
| `.h` 56–65: `reportCameraSight` | §5 |
| `.h` 77–87, 91–95, 98–106: the properties | §2, §4 |
| `.h` 111–112: `m_followTracking` | §4 |
