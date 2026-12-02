<!-- SPDX-License-Identifier: BUSL-1.1 -->
<!-- lint-external-ref: FBox::GetVertices -- Unreal Engine 5.6 method (Math/Box.h), outside every scan root -->
<!-- lint-external-ref: FRotator::Quaternion -- Unreal Engine 5.6 method (Math/Rotator.h), outside every scan root -->
<!-- lint-external-ref: CoreMinimal.h -- Unreal Engine 5.6 header (Runtime/Core/Public), outside every scan root -->
# `CameraMathUImpl.h` — rationale

`Source/OGBrawlerUnreal/CameraMathUImpl.h` is Unreal's math policy for og-brawler's camera director
(`OGBrawler/Presentation/BrawlerCameraDirector.h`, its rationale §3). It has no prohibitions, so it has no guards file.

## 1. What it is

`cameraMathUImpl::UnrealCameraMath` names Unreal's own types for the director's template: `Vector` is `FVector`, `Quat`
is `FQuat`, `Box` is `FBox`, `Points` is `TArray<FVector>`, and `ForceInitToZero` is `EForceInit::ForceInitToZero`.
`brawlerCameraDirector::frameGroup<UnrealCameraMath>` therefore compiles to the calls `ASharedIsometricCameraActor::Tick`
made before og-brawler-bevy task 48 moved the block down: `FBox(positions)`, `FQuat::Inverse`, `FBox::GetVertices`,
`FQuat::RotateVector`, `FBox::operator+=`, `GetExtent`, `GetCenter` and the `FVector` operators, in the same order.
That is how the move keeps Unreal at 0 ulp (the task's record-and-replay comparison).

`quatOfRotator` (`FRotator::Quaternion`), `forwardOf` (`FQuat::GetForwardVector`) and `add` (`TArray::Add`) complete
the policy for `brawlerCameraDirector::Director<UnrealCameraMath>`, which no Unreal code instantiates today; the Unreal
test target uses the policy to compare it with og-brawler's `GlmCameraMath`.

## 2. Why it is a header of its own

It is header-only and includes only `CoreMinimal.h`, so the og-brawler-tests files (`PresentationReplayTest.cpp`,
`BrawlerCameraDirectorTest.cpp`) can include it from the `OGBrawlerTests` target, which compiles og-brawler and Core but
not this module's `.cpp` files. The same pattern as `PresentationRecordUImpl.h` (og-brawler-bevy task 62).
