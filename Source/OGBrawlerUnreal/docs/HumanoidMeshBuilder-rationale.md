<!-- SPDX-License-Identifier: BUSL-1.1 -->
# HumanoidMeshBuilder — rationale

Source: `Source/OGBrawlerUnreal/HumanoidMeshBuilder.h` and `Source/OGBrawlerUnreal/HumanoidMeshBuilder.cpp`. Neither has
a guards document: nothing in them carries a `⛔` tag. The tessellation they copy lives in og-brawler
(`OGBrawler/Presentation/HumanoidTessellation.h`, `OGBrawler/docs/HumanoidTessellation-rationale.md`).

## 1. What it is for

Unreal's side of the brawler's body mesh. `AOGBrawlerUECharacter::RebuildHumanoidMesh` calls
`HumanoidMeshBuilder::buildEllipsoidSection` three times (head, torso, legs; 12 × 16) and hands each
`HumanoidMeshBuilder::SectionGeometry` to the procedural mesh component's linear-colour section call.

Since og-brawler-bevy task 34 (2026-12-01) the namespace is a **copier**: each of its three functions
(`buildEllipsoidSection`, `buildConvexHullSection`, `buildTaperedCylinderSection`) runs og-brawler's builder of the same
name into a `humanoidTessellation::SectionGeometry` and copies it into Unreal's arrays. The functions' names, parameters
and `SectionGeometry` did not change, so `OGBrawlerUECharacter.cpp` did not change either. Before task 34 the builders'
math was here; it moved to og-brawler line for line, so that another host draws the same body.

## 2. The copy

`copyTessellatedSection` resets all six arrays, then copies each element:

* positions and normals through `ueNative::toFVector`: each float widens to Unreal's double exactly;
* UVs as `FVector2D(u, v)`, the same float-to-double widening;
* tangents as Unreal's procedural-mesh tangent, from the tangent direction and the `flipTangentY` flag;
* indices as they are;
* the vertex-colour array stays empty, as before (the brawler is tinted by its material, not per vertex).

Nothing is computed here, and the copy changes no value: the floats Unreal receives are the floats og-brawler computed.
The data stays in Unreal's axes and centimetres, the frame `CharacterVisualizationData.h` is authored in, so no frame
conversion happens on this path. og-brawler's `BrawlerModel.h` converts the same data to the sim frame for other hosts.

## 3. Bit-identical across the move (task 34)

FNV-1a 64 over each section's positions, normals, UVs, tangents (direction, then the flip flag as one byte) and
indices, in the doubles and int32s Unreal stores, recorded twice before the move and twice after:

| section | before | after |
|---|---|---|
| head | `e19b23e30748b3e8` | `e19b23e30748b3e8` |
| torso | `ff1a304902007eee` | `ff1a304902007eee` |
| legs | `42c55bc7de05c9a9` | `42c55bc7de05c9a9` |

* a one-off harness that compiled this file (the pre-move version unmodified, then the copier) with stand-ins for the
  engine types built on `std::`, at the module's own compiler flags (`/fp:precise`);
* a temporary probe in `RebuildHumanoidMesh`, in the Editor build, logged on a dedicated server and a client.

All four agree. The record is in task 34's implementation notes. No test in the tree pins these hashes: they depend on
the platform's `sinf`, and og-brawler-tests runs on more than one (`HumanoidTessellation-rationale.md` §3).

## 4. Where the comments went

The comments this file held before task 34 described the tessellation (the grid, the normals, the tangent fallback, the
bitangent sign, the winding convention and the cylinder's normals). They moved with the code, verified, to
`HumanoidTessellation-rationale.md` §4-§6. Two were wrong and are corrected there: the ellipsoid's tangent does not
vanish at the poles, and cross(normal, tangent) points along −V, not +V.
