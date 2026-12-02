<!-- SPDX-License-Identifier: BUSL-1.1 -->
<!-- lint-external-ref: MaintainXFOV -- Unreal Engine 5.6 enumerator AspectRatio_MaintainXFOV's short name (EngineTypes.h), outside every scan root -->
<!-- lint-external-ref: BaseEngine.ini -- Unreal Engine 5.6 config file (Engine/Config), outside every scan root -->
<!-- lint-external-ref: FMinimalViewInfo::CalculateProjectionMatrixGivenViewRectangle -- Unreal Engine 5.6 method (CameraStackTypes.cpp), outside every scan root -->
<!-- lint-external-ref: CameraStackTypes.cpp -- Unreal Engine 5.6 source file (Runtime/Engine/Private/Camera), outside every scan root -->
# The shared isometric camera actor — guards

Prohibitions with a tagged site in `Source/OGBrawlerUnreal/SharedIsometricCameraActor.cpp`. The header,
`SharedIsometricCameraActor.h`, has no tag. Ids are opaque, stable, and retired rather than reused. The reasoning lives
in `SharedIsometricCameraActor-rationale.md`.

The file was converted to the comment rule by og-brawler-bevy task 48 (2026-12-02). Each entry quotes the source comment
it replaced ("Was, in source") and says what was checked before the move.

---

## G-01 — the camera renders `FieldOfView` as the horizontal FOV: the `MaintainXFOV` override stays

**Site:** the `m_camera->bOverrideAspectRatioAxisConstraint = true;` statement in the constructor (and the
`AspectRatioAxisConstraint = AspectRatio_MaintainXFOV` line after it).

**Was, in source:**

> Render FieldOfView as the HORIZONTAL FOV at every aspect. Without this override the LocalPlayer default applies,
> which is MaintainYFOV (BaseEngine.ini [/Script/Engine.LocalPlayer]); CameraStackTypes.cpp
> CalculateProjectionMatrixGivenViewRectangle then fixes the VERTICAL FOV at the camera's 16:9 reference AspectRatio
> and the window aspect only widens or narrows the horizontal, so off 16:9 the render would not match the framing below
> (horizontalFovDeg / isoFramingDistance assume a horizontal-FOV renderer).

**The prohibition.** ⛔ Do not remove the override or change the constraint.

**The consequence.** Off 16:9 the picture and the framing disagree: the group framing (`isoFramingDistance`, through
og-brawler's `brawlerCameraDirector::frameGroup`) computes the distance for a horizontal FOV it no longer gets, so a
wide window frames too loosely and a narrow one cuts the outermost brawlers. No error.

**Checked (UE 5.6, 2026-12-02).** `BaseEngine.ini` sets `AspectRatioAxisConstraint=AspectRatio_MaintainYFOV` for the
local player; `FMinimalViewInfo::CalculateProjectionMatrixGivenViewRectangle` is in `CameraStackTypes.cpp`. The solo
camera has the same override (`OGBrawlerUECharacter-rationale.md` §14), and `dAttackCameraBehaviour::horizontalFovDeg`
converts a shorter-axis FOV to the horizontal one both cameras render.

**What breaks if the tag moves.** Nothing checks it; only a PIE run at another aspect shows it.

---

## G-02 — the [Camera.sight] readout reads the solo settings through the character's one accessor

**Site:** the `const dAttackCameraBehaviour::OrbitCameraSettings solo = AOGBrawlerUECharacter::orbitCameraSettingsFromCVars();`
statement in `reportCameraSight`.

**Was, in source:**

> The solo settings come from the character's one accessor (the same call its Tick makes), never from a second copy of
> the og.cam.* CVar logic.

**The prohibition.** ⛔ Do not read the og.cam.* console variables here directly, and do not build the solo settings any
other way.

**The consequence.** The readout is how a tuning session reads the camera's sight; a second copy of the console-variable
logic drifts from the one the camera uses, and the readout then reports a camera that is not on screen. The shared
camera's `Tick` uses the same accessor for `og.iso.matchSolo`.

**Checked (2026-12-02).** `AOGBrawlerUECharacter::orbitCameraSettingsFromCVars` is the only function that turns the
og.cam.* variables into `OrbitCameraSettings`; the character's `Tick` and seed, this readout and this actor's `Tick` call
it.

**What breaks if the tag moves.** Nothing checks it.
