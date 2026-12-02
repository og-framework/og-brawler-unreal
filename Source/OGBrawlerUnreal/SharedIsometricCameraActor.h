// SPDX-License-Identifier: BUSL-1.1
// docs/SharedIsometricCameraActor-rationale.md · docs/SharedIsometricCameraActor-guards.md

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Camera/CameraComponent.h"
#include "OGBrawler/DAttackCamera.h"
#include "OGBrawler/Presentation/BrawlerCameraDirector.h"
#include "SharedIsometricCameraActor.generated.h"

UCLASS()
class ASharedIsometricCameraActor : public AActor
{
    GENERATED_BODY()
public:
    ASharedIsometricCameraActor();
    virtual void Tick(float DeltaSeconds) override;

    void setOwningWorld(UWorld* world) { m_owningWorld = world; }

    static FRotator resolveIsoRotation(const ASharedIsometricCameraActor* source = nullptr);

    static float viewportAspectRatio();

    static dAttackCameraBehaviour::IsoFramingSettings resolveIsoFramingSettings(
        const ASharedIsometricCameraActor* source = nullptr);

    static bool matchesSoloCamera();

    static void reportCameraSight(bool onDemand);

private:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category=Camera, meta=(AllowPrivateAccess="true"))
    USceneComponent* m_root;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category=Camera, meta=(AllowPrivateAccess="true"))
    UCameraComponent* m_camera;

    UPROPERTY(EditAnywhere, Category=Iso) float m_yawDegrees       = brawlerCameraDirector::kIsoYawDeg;
    UPROPERTY(EditAnywhere, Category=Iso) float m_pitchDegrees     = brawlerCameraDirector::kIsoPitchDeg;
    UPROPERTY(EditAnywhere, Category=Iso) float m_fovDegrees       = brawlerCameraDirector::kIsoFovDeg;
    UPROPERTY(EditAnywhere, Category=Iso) float m_minDistanceCm    = brawlerCameraDirector::kIsoMinDistanceCm;
    UPROPERTY(EditAnywhere, Category=Iso) float m_maxDistanceCm    = brawlerCameraDirector::kIsoMaxDistanceCm;
    UPROPERTY(EditAnywhere, Category=Iso) float m_marginHCm        = brawlerCameraDirector::kIsoMarginHCm;
    UPROPERTY(EditAnywhere, Category=Iso) float m_marginVCm        = brawlerCameraDirector::kIsoMarginVCm;
    UPROPERTY(EditAnywhere, Category=Iso) float m_positionDeadzoneCm = brawlerCameraDirector::kIsoPositionDeadzoneCm;
    UPROPERTY(EditAnywhere, Category=Iso) float m_positionStopCm   = brawlerCameraDirector::kIsoPositionStopCm;
    UPROPERTY(EditAnywhere, Category=Iso) float m_positionLerpSpeed = brawlerCameraDirector::kIsoPositionLerpSpeed;

    bool m_followTracking = false;

    TWeakObjectPtr<UWorld> m_owningWorld;
};
