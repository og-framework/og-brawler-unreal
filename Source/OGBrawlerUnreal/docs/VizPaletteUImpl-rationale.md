<!-- SPDX-License-Identifier: BUSL-1.1 -->
# VizPaletteUImpl — rationale

Source: `Source/OGBrawlerUnreal/VizPaletteUImpl.h`. This file has no guards document: nothing in the header carries a
`⛔` tag. The values it converts live in og-brawler's `OGBrawler/Presentation/VizPalette.h`
(`OGBrawler/docs/VizPalette-rationale.md`); og-brawler-tests' `PresentationPaletteTest.cpp` checks what this header
returns.

## 1. What it is for

Unreal's side of the presentation palette (og-brawler-bevy task 33, 2026-12-01). Two calls, one per table:

* `vizPaletteUImpl::vizColor(colorId)` returns the `FColor` of a visualization colour id. The renderer's `idToColor`
  (`DAttackCircularVisualizationUImpl.cpp`) forwards to it.
* `vizPaletteUImpl::brawlerColor(id)` returns the `FLinearColor` tint of a brawler with sim id `id`.
  `AOGBrawlerUECharacter::GetBrawlerColor` forwards to it with the character's `GetSimCharacterId()`.

Before task 33, `idToColor` was a `switch` over Unreal's `FColor` constants and `GetBrawlerColor` indexed the
character file's own `kBrawlerPalette`. Both return the same values as before, for every colour id and sim id the
test covers (§3).

## 2. The conversions

* `toFColor` copies an `Srgb8Color` into an `FColor`, channel for channel, alpha included.
* `toFLinearColor` copies a `LinearColor` into an `FLinearColor`, channel for channel.

Each takes only its own space's type, so a tint cannot reach `FColor` or a viz colour `FLinearColor` by mistake.
That matters for the tints: Unreal's `FLinearColor(const FColor&)` converts its argument from sRGB to linear, so a
tint passed through an `FColor` would come out a different colour.

`brawlerColor` returns `FLinearColor::White` while the sim id is `SimCharacterId::None` (on the authority before
registration assigns the id, on a client before it replicates in; `OGBrawlerUECharacter-rationale.md` §5). A
`checkf` after that branch keeps `None` out of `vizPalette::tintIndexFor`, where `0 - 1` would wrap to entry 5, a real
colour. The branch and the `checkf` were `GetBrawlerColor`'s before task 33; only their place changed.

## 3. Why a header

No test target links `OGBrawlerUnreal`, so a function defined in one of its `.cpp` files cannot be called from a test.
This header needs only Core (`FColor`, `FLinearColor`, `checkf`) and og-brawler, so the `OGBrawlerTests` low-level
test target includes it directly: `OGBrawlerTests.Build.cs` puts `Source/` on that module's include path. The test
then runs the exact code Unreal runs, rather than a copy of it, and compares it with a copy of the code it replaced.

## 4. Scanned by the visualization lint

The file name matches the lint's `VizPalette*` glob, so `tools/lint/visualization_hitbox_isolation.ps1` scans it like
the renderer it serves.
