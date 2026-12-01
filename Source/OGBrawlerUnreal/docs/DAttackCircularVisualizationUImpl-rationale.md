<!-- SPDX-License-Identifier: BUSL-1.1 -->
# DAttackCircularVisualizationUImpl — rationale

Source: `Source/OGBrawlerUnreal/DAttackCircularVisualizationUImpl.cpp` (the declarations are in
`DAttackCircularVisualizationUImpl.h`). This file has no guards document: nothing in the source carries a `⛔` tag.

## 1. What it is for

`DAttackRendererFunctorUImpl` is Unreal's renderer for og-brawler's engine-free visualizations: each of its draw calls
(`drawLine`, `drawCircleArc`, `drawTriangle`, `drawPoint`, `drawSphere`, `drawSolidBox`, `drawMesh`) converts its sim-frame
arguments to Unreal's frame and units (`ueFrame::`) and calls one `DrawDebug*` function on the world it was made with.
`UOGBrawlerSimulatableComponent::TickComponent` makes one per tick and passes it to each world-space visualization it
runs (the radial, aim, projectile, movement, target and block-prediction visualizations; the input-history display
draws on the HUD instead).

## 2. Colours

A draw call names its colour by a colour id. `idToColor` turns the id into an `FColor` by forwarding to
`vizPaletteUImpl::vizColor`, which reads og-brawler's `vizPalette::kVizColors` (`OGBrawler/docs/VizPalette-rationale.md`
has the table and where each value came from). Until og-brawler-bevy task 33 the table was a `switch` in this file; the
values did not change.

`drawMesh` takes its alpha per call (150 by default) and writes it over the colour's alpha. `drawPoint` does not use the
palette: it draws `FColor::Red`.

## 3. Notes on two draw calls

The two comments this file carried until task 33, kept here as they were, each followed by what is true today.

`drawPoint`:

> Hit-indicator: 50 cm red sphere on the hit position. Previously this used DrawDebugPoint with size 50, which UE
> renders as a large red square at that size.

It draws a red sphere of radius 50 cm (16 segments) at the point, for 0.5 s. No visualization calls `drawPoint` today
(checked 2026-12-01: no call in og-brawler or `Source/`); the hit indicators call `drawSphere` (below). The history in
the second sentence predates the repository's public history and could not be checked.

`drawSphere`:

> Default lifetime = -1.f → single-frame draw (UE convention for "this frame only").
> The visualization is re-invoked every frame from OGBrawlerSimulatableComponent::TickComponent,
> so a multi-frame persistence on a moving sphere (e.g. the GuardFlinch indicator
> following the character through the flinch duration) leaves a trail. Callers that
> know the sphere position is static for the duration can pass a positive lifetime to
> keep the sphere visible after the underlying data has been cleared.

Checked 2026-12-01. `TickComponent` runs the visualizations every tick. The GuardFlinch indicator
(`DAttackTargetVisualizationTwo.h`) draws with the default lifetime. The callers that pass a positive lifetime draw at a
fixed position: a hit in `DAttackRadialVisualization.h` (0.333 s) and a blocked projectile in
`BrawlerProjectileVisualization.h` (its residual seconds). A live projectile passes 0.
