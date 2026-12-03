<!-- SPDX-License-Identifier: BUSL-1.1 -->
# PresentationRecordUImpl — rationale

Source: `Source/OGBrawlerUnreal/PresentationRecordUImpl.h`. This file has no guards document: nothing in the header
carries a `⛔` tag. The recorder that writes the format is `PresentationRecorderUImpl.cpp`
(`PresentationRecorderUImpl-rationale.md`); the test that reads it is og-brawler-tests' `PresentationReplayTest.cpp`
(`PresentationReplayTest-rationale.md` in that repository's docs).

## 1. What it is for

The presentation recording's one definition (og-brawler-bevy task 62, 2026-12-02). Unreal writes records with
`presentationRecord::encode`; the engine-free replay reads them with `presentationRecord::decode`. Both include this
header, so a field cannot be written in one order and read in another: each record's field order is written once, in
its `fields` visitor, and the writer (`LineWriter`) and the reader (`LineReader`) both walk it.

The header includes only og-brawler headers, glm and the standard library, so the test module can include it. It lives
in `Source/OGBrawlerUnreal` because it is the Unreal recorder's format; og-brawler-tests reaches it through
`Source/` on its include path (`OGBrawlerTests.Build.cs`), which is also why the test's content is compiled only in
the Unreal build.

## 2. The text format

One record per line. A line is the record's kind, then its fields, separated by single spaces:

| field type | written as |
|---|---|
| `float` | its bit pattern, 8 hex digits |
| `double` | its bit pattern, 16 hex digits |
| integer, enum | decimal |
| `bool` | `0` or `1` |
| string | the hex of its UTF-8 bytes; `~` for the empty string |
| `glm::vec2`, `glm::vec3`, `glm::dvec3` | its components, in order |
| vector | its element count, then the elements |

Floats are written as bits, so a replay compares at 0 ulp and a `-0` stays a `-0`. Hex strings keep every line one
token per field: no quoting and no escapes. `decode` refuses a line whose kind is unknown, whose tokens do not parse,
or that has tokens left over; the replay reports such a line as `does not decode`.

## 3. The records

`Header` (`H`) is the first line: `kFormatVersion`, the world's net mode and the map name. `FrameStart` (`F`) opens a
frame: the frame number (the engine's frame counter), the world's delta seconds and the application's delta seconds.

Every other record is **placed**: its first three fields are a `Placement` (frame, sequence number within the frame,
tick group), and its type names its `Seam`:

| kind | record | seam | written by |
|---|---|---|---|
| `CS` | `SoloCameraSeed` | camera | the character's seed of the solo camera |
| `CI` | `SoloCameraIntegrate` | camera | the character's solo-camera step: the raw inputs, the built `OrbitCameraInput`, the state before and after |
| `CB` | `SoloCameraBoom` | camera | the boom and FOV the character applies: rotation, arm length, FOV before, computed and after |
| `SC` | `SharedCamera` | camera | the shared camera actor's tick: its settings, the local brawlers' positions, the rotation, the framing and the follow step |
| `VB` / `VC` / `VE` | `VizBegin` / `VizCall` / `VizEnd` | visualization | the component around one visualization pass, and each seam call inside it |
| `HB` | `HudBegin` | HUD | the HUD's draw: local player, canvas size, small font |
| `HS` | `HudSection` | HUD | the HUD section about to draw, with its inputs |
| `HM` / `HT` / `HR` / `HL` | `HudMeasure` / `HudText` / `HudRect` / `HudLine` | HUD | the HUD's four canvas calls |

A `VizCall` carries any of the seven seam calls in three arrays, `points`, `scalars` and `words`, in the seam call's
argument order. A solid box's rotation is nine scalars, column by column; a mesh's words are the colour id, the alpha
and then the indices.

A HUD call's tick group is `kNotTicked`: the HUD draws from the viewport, outside the tick groups.

A `HudSection` of kind `JoinScreen` carries one more field after the others, `joinScreen`, a `JoinScreenView`: what
the join screen's draw reads from `brawlerJoinScreen::JoinScreenModel` (the list rows, the focus, the field's text and
the text before its cursor, whether it accepts input, the status line's tone and two lines) and the build label it was
given. Its `scale` is `joinScreenUImpl::scale()`. `joinScreenViewOf` fills the view from the model, so the HUD's
recorder block and the view cannot disagree on where a value comes from (og-brawler-bevy task 37a, 2026-12-03). The
field is written only for that kind, so every other section's line is unchanged and `kFormatVersion` stays 1. A
join-screen line written before this field existed does not decode; no kept recording has one, because the replay did
not draw the join screen then and no front-end session was recorded.

## 4. The size tripwires

Each serialized struct that this header does not own (the camera's settings, input and state, the iso framing
settings, the controls HUD's input, the scoreboard row) has a `static_assert` on its size beside its `fields` visitor.
The join screen's view is this header's own, but it copies three og-brawler structs (`JoinListEntry`, `JoinFocus`,
`JoinStatusLine`), so those have the same tripwire beside `joinScreenViewOf`.
A field added to one of them changes its size and stops the build at that line, with a message that says to give the
field a place in `fields`. Without it, the recorder would drop the new field silently, and a replay would pass while
the field was ignored.

The sizes were checked by compiling (task 62's first build stopped at `ControlsHudInput`: its scheme is a 4-byte enum,
so the struct is 8 bytes, not 5).
