// SPDX-License-Identifier: BUSL-1.1
// docs/DAttackCircularVisualizationUImpl-rationale.md

#include "DAttackCircularVisualizationUImpl.h"
#include "OGBrawlerUnreal/VizPaletteUImpl.h"
#include "OGSimulationUnreal/UEFrameConversion.h"
#include "OGSimulationUnreal/UEWorldAnchorConfig.h"
#include "DrawDebugHelpers.h"

namespace
{
	FColor idToColor(unsigned int id)
	{
		return vizPaletteUImpl::vizColor(id);
	}

	FVector positionToUe(const glm::vec3& position)
	{
		return ueFrame::positionToUe(position, ueWorldAnchor::anchor());
	}
}

void DAttackRendererFunctorUImpl::drawLine(glm::vec3 start, glm::vec3 end, unsigned int colorId, float thickness)  const
{
	DrawDebugLine(m_world, positionToUe(start), positionToUe(end), idToColor(colorId), false, -1.f, 0,
		static_cast<float>(ueFrame::lengthToUe(thickness)));
}

void DAttackRendererFunctorUImpl::drawCircleArc(glm::vec3 centerPosition, glm::vec3 direction, float radius, float angle, unsigned int colorId, float thickness) const
{
	DrawDebugCircleArc(m_world, positionToUe(centerPosition), static_cast<float>(ueFrame::lengthToUe(radius)),
		ueFrame::directionToUe(direction), angle, 10, idToColor(colorId), false, -1.f, 5,
		static_cast<float>(ueFrame::lengthToUe(thickness)));
}

void DAttackRendererFunctorUImpl::drawTriangle(glm::vec3 one, glm::vec3 two, glm::vec3 three, unsigned int colorId) const
{
	std::vector<glm::vec3> verts;
	verts.push_back(one);
	verts.push_back(two);
	verts.push_back(three);
	std::vector<unsigned int> indices;
	indices.resize(3);
	indices[0] = 0; indices[1] = 2; indices[2] = 1;

	TArray<FVector> uVerts;
	for (const glm::vec3& vert : verts)
		uVerts.Add(positionToUe(vert));

	TArray<int32> fIndices;
	for (unsigned int index : indices)
		fIndices.Add(index);
	if constexpr (ueFrame::kReflects)
		fIndices.Swap(1, 2);

	DrawDebugMesh(m_world, uVerts, fIndices, idToColor(colorId), false, -1.f, 5.f);
}

void DAttackRendererFunctorUImpl::drawPoint(glm::vec3 point) const
{
	DrawDebugSphere(m_world, positionToUe(point), 50.f, 16, FColor::Red, false, 0.5f, 0);
}

void DAttackRendererFunctorUImpl::drawSphere(glm::vec3 position, float radius, unsigned int colorId, float lifetime) const
{
	DrawDebugSphere(m_world, positionToUe(position), static_cast<float>(ueFrame::lengthToUe(radius)), 16,
		idToColor(colorId), false, lifetime, 0);
}

void DAttackRendererFunctorUImpl::drawSolidBox(glm::vec3 position, const glm::mat3& rotation, glm::vec3 extents, unsigned int colorId) const
{
	FTransform uTransform = ueFrame::transformToUe(glm::mat4(rotation));
	FQuat uRotation = uTransform.GetRotation();
	DrawDebugSolidBox(m_world, positionToUe(position), ueFrame::halfExtentsToUe(extents), uRotation, idToColor(colorId),
		false, -1.f, 0);
}

void DAttackRendererFunctorUImpl::drawMesh(const std::vector<glm::vec3>& vertices, const std::vector<unsigned int>& indicies, unsigned int colorId, unsigned int alpha) const
{
	TArray<FVector> uVertices;
	TArray<int32> uIndices;

	for (const glm::vec3& vert : vertices)
		uVertices.Add(positionToUe(vert));

	for (unsigned int index : indicies)
		uIndices.Add(index);
	if constexpr (ueFrame::kReflects)
	{
		for (int32 first = 0; first + 2 < uIndices.Num(); first += 3)
			uIndices.Swap(first + 1, first + 2);
	}

	FColor color = idToColor(colorId);
	color.A = static_cast<uint8>(alpha);
	DrawDebugMesh(m_world, uVertices, uIndices, color, false, -1.f, 4.f);
}

