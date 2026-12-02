// SPDX-License-Identifier: BUSL-1.1
// docs/OGBrawlerPlayerController-rationale.md · docs/OGBrawlerPlayerController-guards.md

#include "OGBrawlerPlayerController.h"
#include "OGBrawlerSimulationManager.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/LocalPlayer.h"
#include "Engine/ChildConnection.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Camera/PlayerCameraManager.h"
#include "EngineUtils.h"
#include "OGBrawlerUECharacter.h"
#include "OGBrawlerPlayerCameraManager.h"
#include "SharedIsometricCameraActor.h"
#include "JoinScreenUImpl.h"
#include "OGBrawlerJoinSessionSubsystem.h"
#include "OGBrawler/Presentation/BrawlerCameraDirector.h"

#include <cstddef>
#include <optional>

// ⛔G-08  docs/OGBrawlerPlayerController-guards.md
#if !UE_BUILD_SHIPPING
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "OGBrawlerSimulatableComponent.h"

#include <string_view>

namespace
{

TAutoConsoleVariable<FString> CVarLocalPlayerScript(
    TEXT("og.test.localPlayerScript"),
    TEXT(""),
    TEXT("Agent lever for local co-op, not in Shipping. Steps such as join@10;join@15;leave@30: seconds after the primary ")
    TEXT("player's brawler registers in the session. Read once, at the primary local controller's first tick. Empty is off."),
    ECVF_Default);

uint32 localPlayerScriptElapsedMilliseconds(double startSeconds)
{
    const double elapsed = (FPlatformTime::Seconds() - startSeconds) * 1000.0;
    if (elapsed <= 0.0)
        return 0u;
    if (elapsed >= static_cast<double>(brawlerLocalPlayerScript::kMaxMilliseconds))
        return brawlerLocalPlayerScript::kMaxMilliseconds;
    return static_cast<uint32>(elapsed);
}

} // namespace
#endif

AOGBrawlerPlayerController::AOGBrawlerPlayerController()
{
    // ⛔G-01  docs/OGBrawlerPlayerController-guards.md
    bAutoManageActiveCameraTarget = false;

    // ⛔G-02  docs/OGBrawlerPlayerController-guards.md
    PlayerCameraManagerClass = AOGBrawlerPlayerCameraManager::StaticClass();
}

void AOGBrawlerPlayerController::JoinLocalPlayer()
{
    UWorld* world = GetWorld();
    if (world == nullptr) return;

    UGameInstance* const gameInstance        = GetGameInstance();
    const int32          localPlayersBefore  = (gameInstance != nullptr) ? gameInstance->GetNumLocalPlayers() : 0;

    UGameplayStatics::CreatePlayer(world, /*ControllerId=*/-1, /*bSpawnPlayerController=*/true);

    UGameViewportClient* const viewportClient = world->GetGameViewport();
    // ⛔G-03  docs/OGBrawlerPlayerController-guards.md
    if (viewportClient != nullptr && gameInstance != nullptr
        && gameInstance->GetNumLocalPlayers() == localPlayersBefore
        && localPlayersBefore >= viewportClient->MaxSplitscreenPlayers)
    {
        if (UOGBrawlerJoinSessionSubsystem* session = gameInstance->GetSubsystem<UOGBrawlerJoinSessionSubsystem>())
            session->noteLocalPlayerLimitReached(viewportClient->MaxSplitscreenPlayers);
    }

    if (UGameViewportClient* viewport = world->GetGameViewport())
    {
        viewport->SetForceDisableSplitscreen(true);
        viewport->UpdateActiveSplitscreenType();
    }

    if (UGameInstance* gi = GetGameInstance())
    {
        for (ULocalPlayer* lp : gi->GetLocalPlayers())
        {
            if (lp == nullptr) continue;
            if (AOGBrawlerPlayerController* siblingPc = Cast<AOGBrawlerPlayerController>(lp->GetPlayerController(world)))
            {
                siblingPc->refreshViewTarget();
            }
        }
    }
}

void AOGBrawlerPlayerController::LeaveLocalPlayer()
{
    UWorld* world = GetWorld();
    if (world == nullptr) return;

    UGameInstance* gameInstance = GetGameInstance();
    if (gameInstance == nullptr || GetLocalPlayer() == nullptr) return;

    const TArray<ULocalPlayer*>& localPlayers = gameInstance->GetLocalPlayers();
    if (localPlayers.Num() <= 1)
    {
        UE_LOG(LogOGJoinScreen, Log, TEXT("OGJoinScreen: leave local player: no other local player to remove; local player 0 stays"));
        return;
    }

    // ⛔G-04  docs/OGBrawlerPlayerController-guards.md
    ULocalPlayer* const leavingPlayer = localPlayers.Last();
    AOGBrawlerPlayerController* const leaving =
        (leavingPlayer != nullptr) ? Cast<AOGBrawlerPlayerController>(leavingPlayer->GetPlayerController(world)) : nullptr;
    if (leaving == nullptr)
    {
        UE_LOG(LogOGJoinScreen, Log, TEXT("OGJoinScreen: leave local player: the last local player has no controller yet; nothing removed"));
        return;
    }

    UE_LOG(LogOGJoinScreen, Log, TEXT("OGJoinScreen: leave local player: removing local player %d of %d"),
        localPlayers.Num() - 1, localPlayers.Num());

    // ⛔G-06  docs/OGBrawlerPlayerController-guards.md
    if (leaving->GetLocalRole() != ROLE_Authority)
        leaving->ServerLeaveLocalPlayer();

    UGameplayStatics::RemovePlayer(leaving, /*bDestroyPawn=*/true);

    if (UGameInstance* gi = GetGameInstance())
    {
        for (ULocalPlayer* remainingLp : gi->GetLocalPlayers())
        {
            if (remainingLp == nullptr) continue;
            if (AOGBrawlerPlayerController* siblingPc = Cast<AOGBrawlerPlayerController>(remainingLp->GetPlayerController(world)))
            {
                siblingPc->refreshViewTarget();
            }
        }
    }
}

void AOGBrawlerPlayerController::ServerLeaveLocalPlayer_Implementation()
{
    UChildConnection* const child  = Cast<UChildConnection>(NetConnection);
    UNetConnection* const   parent = (child != nullptr) ? child->Parent.Get() : nullptr;
    // ⛔G-05  docs/OGBrawlerPlayerController-guards.md
    if (parent == nullptr || parent->Children.Num() == 0 || parent->Children.Last() != child)
    {
        UE_LOG(LogOGJoinScreen, Warning,
            TEXT("OGJoinScreen: refused a local-player leave from %s: not the last split player of its connection"),
            *GetName());
        return;
    }

    parent->Children.Remove(child);
    child->CleanUp();
}

void AOGBrawlerPlayerController::BeginPlayingState()
{
    Super::BeginPlayingState();
    refreshViewTarget();
    fanOutRefreshToSiblings();
}

void AOGBrawlerPlayerController::OnPossess(APawn* pawn)
{
    Super::OnPossess(pawn);
    refreshViewTarget();
    fanOutRefreshToSiblings();
}

void AOGBrawlerPlayerController::OnUnPossess()
{
    Super::OnUnPossess();
    refreshViewTarget();
    fanOutRefreshToSiblings();
}

void AOGBrawlerPlayerController::OnRep_Pawn()
{
    Super::OnRep_Pawn();
    refreshViewTarget();
    fanOutRefreshToSiblings();
}

void AOGBrawlerPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();

    if (InputComponent)
    {
        InputComponent->BindKey(joinScreenUImpl::localCoopAddPlayerKey(),    IE_Pressed, this, &AOGBrawlerPlayerController::JoinLocalPlayer);
        InputComponent->BindKey(joinScreenUImpl::localCoopRemovePlayerKey(), IE_Pressed, this, &AOGBrawlerPlayerController::LeaveLocalPlayer);
    }
}

void AOGBrawlerPlayerController::PlayerTick(float deltaTime)
{
    Super::PlayerTick(deltaTime);
#if !UE_BUILD_SHIPPING
    tickLocalPlayerScript();
#endif
}

#if !UE_BUILD_SHIPPING
void AOGBrawlerPlayerController::tickLocalPlayerScript()
{
    if (!m_localPlayerScriptRead)
    {
        if (!isPrimaryLocalController())
            return;
        m_localPlayerScriptRead = true;

        const FString text = CVarLocalPlayerScript.GetValueOnGameThread();
        m_localPlayerScript = brawlerLocalPlayerScript::parse(std::basic_string_view<TCHAR>(*text, text.Len()));
        if (!m_localPlayerScript.accepted())
        {
            UE_LOG(LogOGJoinScreen, Warning,
                TEXT("OGJoinScreen: local player script refused: token %d \"%s\" is %s; script \"%s\"; no step runs"),
                static_cast<int32>(m_localPlayerScript.badTokenIndex) + 1,
                *text.Mid(static_cast<int32>(m_localPlayerScript.badTokenOffset), static_cast<int32>(m_localPlayerScript.badTokenLength)),
                *joinScreenUImpl::toFString(brawlerLocalPlayerScript::refusalName(m_localPlayerScript.refusal)),
                *text);
            return;
        }
        if (m_localPlayerScript.off())
            return;
        UE_LOG(LogOGJoinScreen, Log, TEXT("OGJoinScreen: local player script armed: steps=%d script \"%s\""),
            static_cast<int32>(m_localPlayerScript.count), *text);
    }

    if (m_localPlayerScript.off() || m_localPlayerScriptNextStep >= m_localPlayerScript.count)
        return;

    if (!m_localPlayerScriptStarted)
    {
        const std::optional<unsigned int> simId = registeredSimIdOfPawn();
        if (!simId.has_value())
            return;
        m_localPlayerScriptStarted      = true;
        m_localPlayerScriptStartSeconds = FPlatformTime::Seconds();
        UE_LOG(LogOGJoinScreen, Log, TEXT("OGJoinScreen: local player script started: the primary brawler registered as sim id %u"),
            *simId);
    }

    const uint32 elapsedMilliseconds = localPlayerScriptElapsedMilliseconds(m_localPlayerScriptStartSeconds);
    const brawlerLocalPlayerScript::Step* const step =
        brawlerLocalPlayerScript::dueStep(m_localPlayerScript, m_localPlayerScriptNextStep, elapsedMilliseconds);
    if (step == nullptr)
        return;

    ++m_localPlayerScriptNextStep;
    UE_LOG(LogOGJoinScreen, Log, TEXT("OGJoinScreen: local player script step %d of %d: %s, due at %.3f s, run at %.3f s"),
        static_cast<int32>(m_localPlayerScriptNextStep), static_cast<int32>(m_localPlayerScript.count),
        *joinScreenUImpl::toFString(brawlerLocalPlayerScript::opName(step->op)),
        step->atMilliseconds / 1000.0, elapsedMilliseconds / 1000.0);

    // ⛔G-07  docs/OGBrawlerPlayerController-guards.md
    if (step->op == brawlerLocalPlayerScript::Op::Join)
        JoinLocalPlayer();
    else
        LeaveLocalPlayer();
}

bool AOGBrawlerPlayerController::isPrimaryLocalController() const
{
    const UGameInstance* const gameInstance = GetGameInstance();
    return IsLocalController() && gameInstance != nullptr && GetLocalPlayer() != nullptr
        && gameInstance->GetFirstGamePlayer() == GetLocalPlayer();
}

std::optional<unsigned int> AOGBrawlerPlayerController::registeredSimIdOfPawn() const
{
    const APawn* const pawn = GetPawn();
    const UOGBrawlerSimulatableComponent* const component =
        (pawn != nullptr) ? pawn->FindComponentByClass<UOGBrawlerSimulatableComponent>() : nullptr;
    const AOGBrawlerSimulationManager* const manager =
        AOGBrawlerSimulationManager::instanceFor(GetWorld(), GetNetMode() != NM_Client);
    if (component == nullptr || manager == nullptr)
        return std::nullopt;

    for (const auto& [simId, registered] : manager->session().getRegisteredComponentsById())
    {
        if (registered.Get() == component)
            return simId;
    }
    return std::nullopt;
}
#endif

void AOGBrawlerPlayerController::fanOutRefreshToSiblings()
{
    UWorld* world = GetWorld();
    if (world == nullptr) return;
    UGameInstance* gi = GetGameInstance();
    if (gi == nullptr) return;

    for (ULocalPlayer* lp : gi->GetLocalPlayers())
    {
        if (lp == nullptr) continue;
        AOGBrawlerPlayerController* siblingPc = Cast<AOGBrawlerPlayerController>(lp->GetPlayerController(world));
        if (siblingPc != nullptr && siblingPc != this)
        {
            siblingPc->refreshViewTarget();
        }
    }
}

AActor* AOGBrawlerPlayerController::computeDesiredViewTarget()
{
    if (!IsLocalController()) return nullptr;
    UWorld* world = GetWorld();
    if (world == nullptr) return nullptr;

    TArray<AOGBrawlerUECharacter*> localBrawlers;
    for (TActorIterator<AOGBrawlerUECharacter> it(world); it; ++it)
    {
        if (it->IsLocallyControlled())
            localBrawlers.Add(*it);
    }

    const std::optional<brawlerCameraDirector::CameraView> view =
        brawlerCameraDirector::viewFor(static_cast<std::size_t>(localBrawlers.Num()));
    if (!view.has_value())
        return nullptr;
    if (*view == brawlerCameraDirector::CameraView::Solo)
        return localBrawlers[0];

    ASharedIsometricCameraActor* cam = findOrSpawnSharedCamera();
    if (cam != nullptr)
        cam->setOwningWorld(world);
    return cam;
}

void AOGBrawlerPlayerController::refreshViewTarget()
{
    AActor* desired = computeDesiredViewTarget();
    if (desired == nullptr)
        return;

    if (auto* pcm = Cast<AOGBrawlerPlayerCameraManager>(PlayerCameraManager))
    {
        pcm->setSuppressPawnFallback(desired != GetPawn());
    }

    if (desired == GetPawn() && brawlerCameraDirector::reseedsSoloCamera(true,
        Cast<ASharedIsometricCameraActor>(GetViewTarget()) != nullptr,
        PlayerCameraManager != nullptr && PlayerCameraManager->PendingViewTarget.Target == desired))
    {
        if (AOGBrawlerUECharacter* brawler = Cast<AOGBrawlerUECharacter>(desired))
            brawler->seedCameraBoomAtIsoRotation();
    }

    SetViewTargetWithBlend(desired, m_viewTargetBlendSeconds);
}

ASharedIsometricCameraActor* AOGBrawlerPlayerController::findOrSpawnSharedCamera()
{
    if (m_sharedCamera.IsValid())
        return m_sharedCamera.Get();

    UWorld* world = GetWorld();

    for (TActorIterator<ASharedIsometricCameraActor> it(world); it; ++it)
    {
        m_sharedCamera = *it;
        return m_sharedCamera.Get();
    }

    m_sharedCamera = world->SpawnActor<ASharedIsometricCameraActor>();
    return m_sharedCamera.Get();
}
