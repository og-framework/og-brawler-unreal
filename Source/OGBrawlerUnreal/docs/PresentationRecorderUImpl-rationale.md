<!-- SPDX-License-Identifier: BUSL-1.1 -->
# PresentationRecorderUImpl — rationale

Source: `Source/OGBrawlerUnreal/PresentationRecorderUImpl.h` and `PresentationRecorderUImpl.cpp`. This file has no
guards document: nothing in either file carries a `⛔` tag. The format it writes is `PresentationRecordUImpl.h`
(`PresentationRecordUImpl-rationale.md`).

## 1. What it is for

The presentation recorder (og-brawler-bevy task 62, 2026-12-02). With `og.test.presentationRecord` set to a name, a
game client writes, per frame, what Unreal's presentation was given and what it did with it:

* **dt**: the world's and the application's delta seconds (the `F` record), and each tick's own `DeltaSeconds`;
* **the solo camera**: its seed, each step's raw inputs and the `OrbitCameraInput` built from them, its state before
  and after, and the boom rotation, arm length and FOV it applies, with the viewport aspect;
* **the shared camera**: its resolved settings, the local brawlers' positions as it collected them, its rotation, the
  framing, the follow step and the location it sets, with the viewport aspect;
* **the visualization seam**: each seam call of each visualization pass, with its arguments;
* **the HUD**: each canvas call (`DrawText`, `DrawRect`, `DrawLine`, `GetTextSize` with its answer), grouped by the
  section that made it, with that section's inputs;
* **for each record**: its tick group and its sequence number within the frame.

og-brawler-tests' `PresentationReplayTest.cpp` replays a recording engine-free and compares at 0 ulp.

## 2. Off by default, and compiled out of Shipping

`OG_PRESENTATION_RECORDER` is `!UE_BUILD_SHIPPING`. Every call site, and this whole `.cpp`, sits inside
`#if OG_PRESENTATION_RECORDER`, so a Shipping build has neither the console variables nor the branches.

In other builds every call site is behind `presentationRecorderUImpl::active()`, which returns `false` at once while
`og.test.presentationRecord` is empty: with the variable off nothing is opened, nothing is written and nothing is logged.
Each site builds its record only inside the branch, so off costs a string-emptiness test per site. The character's two
`recorded…` locals and the shared camera's `recording` flag are the only work done before the branch; they read values
the code reads anyway. The input script (§5) costs, per seeded character tick, a comparison with the first player
controller and, for that one character, an emptiness test of `og.test.presentationInputScript`.

## 3. The console variables

| variable | what it does |
|---|---|
| `og.test.presentationRecord` | the recording's name; empty is off. Letters, digits, `_` and `-`, 1 to 64 characters. The file is `Saved/PresentationRecordings/<name>.ogrec` under the project. A refused name logs `[PresentationRecord.Refused]` at Error and records nothing. |
| `og.test.presentationInputScript` | timed forced keys for the primary local player (§5); empty is off. |

Both are read at run time, so they can be set from the command line (`-ini:Engine:[ConsoleVariables]:name=value`) or
the console. Changing the name closes the open recording and opens the new one. Opening logs
`[PresentationRecord.Open] path=… pid=…`.

## 4. Where records come from

| record | site | tick group |
|---|---|---|
| `CS` | `AOGBrawlerUECharacter::seedCameraBoomAtIsoRotation` | the character's (`TG_PrePhysics`) |
| `CI` | `AOGBrawlerUECharacter::Tick`, after the camera's `integrate` | the character's |
| `CB` | `AOGBrawlerUECharacter::applyCameraStateToBoom` | the character's |
| `SC` | `ASharedIsometricCameraActor::Tick`, at both of its ends (with and without local brawlers) | the actor's (`TG_PrePhysics`) |
| `VB` / `VC` / `VE` | `UOGBrawlerSimulatableComponent::TickComponent`, around and inside the visualization pass | the component's (`TG_DuringPhysics`) |
| `HB`, `HS`, `HM` / `HT` / `HR` / `HL` | `AOGBrawlerUEHUD` | none (`kNotTicked`) |

* **The tick group** is the tick function's actual group, `GetActualTickGroup()`, not the world's current group: the
  during-physics group runs alongside physics, so the world's group can already have moved on.
* **The visualization pass** is recorded by handing it a `RecordingRendererUImpl` that records each call and then
  forwards it to the unchanged `DAttackRendererFunctorUImpl`; with the recorder off the pass gets the plain functor, as
  before. See `OGBrawlerSimulatableComponent-rationale.md` §26.
* **The HUD** records through four members of `AOGBrawlerUEHUD` that hide `AHUD`'s `DrawText`, `DrawRect`, `DrawLine`
  and `GetTextSize` (declared under `#if !UE_BUILD_SHIPPING` in `OGBrawlerUEHUD.h`, the guard Unreal's header tool
  accepts inside a class). Every canvas call the HUD makes goes through one of those four names, so every call is
  recorded; each records and forwards to `AHUD`'s. The sections mark where they start drawing: the scoreboard after its
  rows are gathered, the controls HUD after its input is gathered, the local-player-limit notice after its text is
  known, and the join screen and the two input-history displays at the top of their draw functions.
* **The camera records** are written where the values are, so they need no state of their own: the solo camera's in
  `OGBrawlerUECharacter.cpp` (`OGBrawlerUECharacter-rationale.md` §16), the shared camera's in
  `SharedIsometricCameraActor.cpp`, whose console variables are file-local.

`SharedIsometricCameraActor.cpp` and `OGBrawlerUEHUD.cpp` / `.h` have not been converted to the docs convention; task 62
added code to them and no comments, so they stay in their old convention.

## 5. The input script

`og.test.presentationInputScript` drives the scripted attack-and-guard recording, because nothing else in the game
presses an attack on a schedule. Steps are separated by `;`; a step is the seconds, then `+` (press) or `-` (release),
then an Unreal key name, for example `4+LeftMouseButton;4.3-LeftMouseButton;6+LeftShift;9-LeftShift`.

* The script is read once, at the primary local brawler's first camera tick (`presentationRecorderUImpl::tickInputScript`,
  called from the character's `Tick` for the first player controller's character only). Its seconds count from there.
* The steps are checked before any runs: seconds numeric and not decreasing, a known key. A bad token logs
  `[PresentationRecord.InputScript] refused: bad token …` and no step runs.
* A due step runs Enhanced Input's `Input.+key` / `Input.-key` console command on the world, which presses or
  releases the key for the first player controller through its normal mapping. Each step logs its time and frame.

The script and the recording are independent: either can run without the other.

## 6. Writing

`place` is called once per record, on the game thread (`check`ed). The first record writes the `H` line; the first
record of a frame writes the frame's `F` line and resets the sequence number. Lines are collected per frame and written
in one call when the next frame starts, so a stopped game leaves whole frames (its last frame is not written). Task
62's 40 s sessions, at about 100 frames a second, made recordings of 20 to 36 MB.

The HUD only draws with a rendering viewport: a `-nullrhi` client records the cameras and the visualization but no HUD
records at all, so the HUD's recordings are made windowed.
