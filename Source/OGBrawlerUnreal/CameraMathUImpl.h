#pragma once
// SPDX-License-Identifier: BUSL-1.1
// docs/CameraMathUImpl-rationale.md

#include "CoreMinimal.h"

namespace cameraMathUImpl
{
struct UnrealCameraMath
{
	using Vector = FVector;
	using Quat = FQuat;
	using Box = FBox;
	using Points = TArray<FVector>;

	static constexpr EForceInit ForceInitToZero = EForceInit::ForceInitToZero;

	static Quat quatOfRotator(double pitchDeg, double yawDeg, double rollDeg)
	{
		return FRotator(pitchDeg, yawDeg, rollDeg).Quaternion();
	}

	static Vector forwardOf(const Quat& quat)
	{
		return quat.GetForwardVector();
	}

	static void add(Points& points, const Vector& point)
	{
		points.Add(point);
	}
};
} // namespace cameraMathUImpl
