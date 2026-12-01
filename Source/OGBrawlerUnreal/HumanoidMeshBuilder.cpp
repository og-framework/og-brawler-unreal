// SPDX-License-Identifier: BUSL-1.1
// docs/HumanoidMeshBuilder-rationale.md

#include "HumanoidMeshBuilder.h"
#include "OGSimulationUnreal/UEFrameConversion.h"

#include "OGBrawler/Presentation/HumanoidTessellation.h"

namespace HumanoidMeshBuilder
{

static void copyTessellatedSection(const humanoidTessellation::SectionGeometry& geometry, SectionGeometry& outGeometry)
{
    outGeometry.vertices.Reset();
    outGeometry.triangles.Reset();
    outGeometry.normals.Reset();
    outGeometry.uvs.Reset();
    outGeometry.tangents.Reset();
    outGeometry.vertexColors.Reset();

    outGeometry.vertices.Reserve(static_cast<int32>(geometry.vertices.size()));
    outGeometry.normals.Reserve(static_cast<int32>(geometry.normals.size()));
    outGeometry.uvs.Reserve(static_cast<int32>(geometry.uvs.size()));
    outGeometry.tangents.Reserve(static_cast<int32>(geometry.tangents.size()));
    outGeometry.triangles.Reserve(static_cast<int32>(geometry.triangles.size()));

    for (const glm::vec3& vertex : geometry.vertices)
    {
        outGeometry.vertices.Add(ueNative::toFVector(vertex));
    }
    for (const glm::vec3& normal : geometry.normals)
    {
        outGeometry.normals.Add(ueNative::toFVector(normal));
    }
    for (const glm::vec2& uv : geometry.uvs)
    {
        outGeometry.uvs.Add(FVector2D(uv.x, uv.y));
    }
    for (const humanoidTessellation::Tangent& tangent : geometry.tangents)
    {
        outGeometry.tangents.Add(FProcMeshTangent(ueNative::toFVector(tangent.tangentX), tangent.flipTangentY));
    }
    for (const std::int32_t index : geometry.triangles)
    {
        outGeometry.triangles.Add(index);
    }
}

void buildEllipsoidSection(
    const EllipsoidPart& part,
    int32 latitudeSegments,
    int32 longitudeSegments,
    SectionGeometry& outGeometry)
{
    humanoidTessellation::SectionGeometry geometry;
    humanoidTessellation::buildEllipsoidSection(part, latitudeSegments, longitudeSegments, geometry);
    copyTessellatedSection(geometry, outGeometry);
}

void buildConvexHullSection(
    const ConvexHullPart& part,
    SectionGeometry& outGeometry)
{
    humanoidTessellation::SectionGeometry geometry;
    humanoidTessellation::buildConvexHullSection(part, geometry);
    copyTessellatedSection(geometry, outGeometry);
}

void buildTaperedCylinderSection(
    const TaperedCylinderPart& part,
    SectionGeometry& outGeometry)
{
    humanoidTessellation::SectionGeometry geometry;
    humanoidTessellation::buildTaperedCylinderSection(part, geometry);
    copyTessellatedSection(geometry, outGeometry);
}

} // namespace HumanoidMeshBuilder
