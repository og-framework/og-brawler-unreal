// SPDX-License-Identifier: BUSL-1.1
// docs/OGBrawlerPlayerController-rationale.md · docs/OGBrawlerPlayerController-guards.md

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "OGBrawler/Presentation/BrawlerCameraDirector.h"

#if !UE_BUILD_SHIPPING
#include "OGBrawler/LocalPlayers/LocalPlayerScript.h"

#include <cstddef>
#include <optional>
#endif

#include "OGBrawlerPlayerController.generated.h"

class ASharedIsometricCameraActor;

UCLASS()
class AOGBrawlerPlayerController : public APlayerController
{
    GENERATED_BODY()
public:
    AOGBrawlerPlayerController();

    UFUNCTION(Exec)
    void JoinLocalPlayer();

    UFUNCTION(Exec)
    void LeaveLocalPlayer();

    UFUNCTION(Server, Reliable)
    void ServerLeaveLocalPlayer();

    AActor* computeDesiredViewTarget();

    void refreshViewTarget();

protected:
    virtual void BeginPlayingState() override;
    virtual void OnPossess(APawn* pawn) override;
    virtual void OnUnPossess() override;
    virtual void OnRep_Pawn() override;
    virtual void SetupInputComponent() override;
    virtual void PlayerTick(float deltaTime) override;

private:
    ASharedIsometricCameraActor* findOrSpawnSharedCamera();

    void fanOutRefreshToSiblings();

    UPROPERTY(EditAnywhere, Category=Camera) float m_viewTargetBlendSeconds = brawlerCameraDirector::kViewBlendSeconds;

    TWeakObjectPtr<ASharedIsometricCameraActor> m_sharedCamera;

#if !UE_BUILD_SHIPPING
    void tickLocalPlayerScript();
    bool isPrimaryLocalController() const;
    std::optional<unsigned int> registeredSimIdOfPawn() const;

    brawlerLocalPlayerScript::Script m_localPlayerScript;
    std::size_t m_localPlayerScriptNextStep    = 0u;
    double      m_localPlayerScriptStartSeconds = 0.0;
    bool        m_localPlayerScriptRead        = false;
    bool        m_localPlayerScriptStarted     = false;
#endif
};
