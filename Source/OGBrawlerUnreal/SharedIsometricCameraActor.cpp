// SPDX-License-Identifier: BUSL-1.1
// docs/SharedIsometricCameraActor-rationale.md · docs/SharedIsometricCameraActor-guards.md

#include "SharedIsometricCameraActor.h"
#include "OGBrawlerUECharacter.h"
#include "OGBrawlerSimulationManager.h"
#include "OGBrawler/DAttackCamera.h"
#include "OGBrawler/Presentation/BrawlerCameraDirector.h"
#include "OGBrawlerUnreal/CameraMathUImpl.h"
#include "OGBrawlerUnreal/PresentationRecorderUImpl.h"
#include "EngineUtils.h"
#include "Engine/Engine.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"

namespace
{
    static float g_fovDegrees       = 0.f;
    static float g_pitchDegrees     = 0.f;
    static float g_yawDegrees       = 0.f;
    static float g_minDistanceCm    = 0.f;
    static float g_maxDistanceCm    = 0.f;
    static float g_marginHCm        = 0.f;
    static float g_marginVCm        = 0.f;
    static int32 g_fovAxis          = static_cast<int32>(dAttackCameraBehaviour::kFovAxis);
    static float g_posDeadzoneCm    = 0.f;
    static float g_posStopCm        = 0.f;
    static float g_posLerp          = 0.f;
    static int32 g_matchSolo        = brawlerCameraDirector::kIsoMatchSolo ? 1 : 0;

    static float g_sightGroupHalfH  = 0.f;
    static float g_sightGroupHalfV  = 0.f;
    static int32 g_sightGroupPlayers = 0;
    static TWeakObjectPtr<const ASharedIsometricCameraActor> g_sightCamera;

    struct CameraSightInputs
    {
        float soloBoom;
        float soloFovDeg;
        dAttackCameraBehaviour::FovAxis soloFovAxis;
        float soloFovAtHorizonDeg;
        bool matchSolo;
        dAttackCameraBehaviour::IsoFramingSettings iso;
        float aspect;
    };

    bool sameSightInputs(const CameraSightInputs& a, const CameraSightInputs& b)
    {
        return a.soloBoom == b.soloBoom && a.soloFovDeg == b.soloFovDeg && a.soloFovAxis == b.soloFovAxis
            && a.soloFovAtHorizonDeg == b.soloFovAtHorizonDeg
            && a.matchSolo == b.matchSolo && a.iso.fovDeg == b.iso.fovDeg && a.iso.fovAxis == b.iso.fovAxis
            && a.iso.marginH == b.iso.marginH && a.iso.marginV == b.iso.marginV && a.iso.minDist == b.iso.minDist
            && a.iso.maxDist == b.iso.maxDist && a.aspect == b.aspect;
    }

    static bool g_sightPrinted = false;
    static CameraSightInputs g_lastSightInputs{};

    static FAutoConsoleVariableRef CVarFov(
        TEXT("og.iso.fov"),
        g_fovDegrees,
        TEXT("Shared iso cam: FOV in degrees on the og.iso.fovAxis axis (0 = use actor default; narrower = less perspective distortion; ignored while og.iso.matchSolo is 1)"));

    static FAutoConsoleVariableRef CVarPitch(
        TEXT("og.iso.pitch"),
        g_pitchDegrees,
        TEXT("Shared iso cam: pitch in degrees (0 = use actor default; -30 shallow, -45 classic iso, -60 steep, -90 top-down)"));

    static FAutoConsoleVariableRef CVarYaw(
        TEXT("og.iso.yaw"),
        g_yawDegrees,
        TEXT("Shared iso cam: yaw in degrees (0 = use actor default; 45 classic iso)"));

    static FAutoConsoleVariableRef CVarMinDistance(
        TEXT("og.iso.minDistance"),
        g_minDistanceCm,
        TEXT("Shared iso cam: minimum camera distance in cm (0 = use actor default; ignored while og.iso.matchSolo is 1)"));

    static FAutoConsoleVariableRef CVarMaxDistance(
        TEXT("og.iso.maxDistance"),
        g_maxDistanceCm,
        TEXT("Shared iso cam: maximum camera distance in cm (0 = use actor default)"));

    static FAutoConsoleVariableRef CVarMarginHCm(
        TEXT("og.iso.marginHCm"),
        g_marginHCm,
        TEXT("Shared iso cam: framing margin on the screen's horizontal axis, in world cm at the camera plane (0 = use actor default; ignored while og.iso.matchSolo is 1)"));

    static FAutoConsoleVariableRef CVarMarginVCm(
        TEXT("og.iso.marginVCm"),
        g_marginVCm,
        TEXT("Shared iso cam: framing margin on the screen's vertical axis, in world cm at the camera plane (0 = use actor default; ignored while og.iso.matchSolo is 1)"));

    static FAutoConsoleVariableRef CVarFovAxis(
        TEXT("og.iso.fovAxis"),
        g_fovAxis,
        TEXT("Shared iso cam: the screen axis og.iso.fov spans; 0 = horizontal at every aspect, 1 = the shorter axis (default); ignored while og.iso.matchSolo is 1"));

    static FAutoConsoleVariableRef CVarPosDeadzoneCm(
        TEXT("og.iso.posDeadzoneCm"),
        g_posDeadzoneCm,
        TEXT("Shared iso cam: position deadzone in cm, the error that starts the camera following (0 = use actor default)"));

    static FAutoConsoleVariableRef CVarPosStopCm(
        TEXT("og.iso.posStopCm"),
        g_posStopCm,
        TEXT("Shared iso cam: once following, the error in cm below which the camera holds again; capped at og.iso.posDeadzoneCm (0 = use actor default)"));

    static FAutoConsoleVariableRef CVarPosLerp(
        TEXT("og.iso.posLerp"),
        g_posLerp,
        TEXT("Shared iso cam: position lerp speed (0 = use actor default)"));

    static FAutoConsoleVariableRef CVarMatchSolo(
        TEXT("og.iso.matchSolo"),
        g_matchSolo,
        TEXT("Shared iso cam: 1 (default) = match the solo camera: its FOV and FOV axis (og.cam.fov / og.cam.fovAxis) and margins equal to ")
        TEXT("what the solo camera sees around its player at og.cam.boomTarget, so every outermost local player keeps the solo view's reach ")
        TEXT("(og.iso.fov, og.iso.fovAxis, og.iso.marginHCm / marginVCm and og.iso.minDistance are then ignored); 0 = the iso camera's own settings"));

    static FAutoConsoleCommand CmdPrintSight(
        TEXT("og.cam.printSight"),
        TEXT("Prints the [Camera.sight] line: the solo boom and FOV (at the target pitch, plus the horizon FOV), what the solo camera sees around its player (reach, m), og.iso.matchSolo, ")
        TEXT("the iso margins and FOV in use and the iso distance for the current group"),
        FConsoleCommandDelegate::CreateLambda([]() { ASharedIsometricCameraActor::reportCameraSight(true); }));
}

ASharedIsometricCameraActor::ASharedIsometricCameraActor()
{
    PrimaryActorTick.bCanEverTick = true;
    bFindCameraComponentWhenViewTarget = true;

    m_root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    RootComponent = m_root;

    m_camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    m_camera->SetupAttachment(m_root);
    m_camera->ProjectionMode = ECameraProjectionMode::Perspective;
    m_camera->FieldOfView = dAttackCameraBehaviour::horizontalFovDeg(
        matchesSoloCamera() ? dAttackCameraBehaviour::kFovDeg : m_fovDegrees, dAttackCameraBehaviour::kFovAxis, 16.f / 9.f);
    m_camera->bConstrainAspectRatio = false;
    // ⛔G-01  docs/SharedIsometricCameraActor-guards.md
    m_camera->bOverrideAspectRatioAxisConstraint = true;
    m_camera->AspectRatioAxisConstraint = AspectRatio_MaintainXFOV;

    SetActorRotation(FRotator(m_pitchDegrees, m_yawDegrees, 0.f));
}

FRotator ASharedIsometricCameraActor::resolveIsoRotation(const ASharedIsometricCameraActor* source)
{
    if (source == nullptr)
        source = GetDefault<ASharedIsometricCameraActor>();

    const float pitchDegrees = !FMath::IsNearlyZero(g_pitchDegrees) ? g_pitchDegrees : source->m_pitchDegrees;
    const float yawDegrees   = !FMath::IsNearlyZero(g_yawDegrees)   ? g_yawDegrees   : source->m_yawDegrees;
    return FRotator(pitchDegrees, yawDegrees, 0.f);
}

float ASharedIsometricCameraActor::viewportAspectRatio()
{
    float aspect = 1.f;
    if (GEngine && GEngine->GameViewport && GEngine->GameViewport->Viewport)
    {
        const FIntPoint size = GEngine->GameViewport->Viewport->GetSizeXY();
        if (size.Y > 0)
            aspect = static_cast<float>(size.X) / static_cast<float>(size.Y);
    }
    return aspect;
}

dAttackCameraBehaviour::IsoFramingSettings ASharedIsometricCameraActor::resolveIsoFramingSettings(
    const ASharedIsometricCameraActor* source)
{
    if (source == nullptr)
        source = GetDefault<ASharedIsometricCameraActor>();

    dAttackCameraBehaviour::IsoFramingSettings settings;
    settings.fovDeg  = g_fovDegrees    > 0.f ? g_fovDegrees    : source->m_fovDegrees;
    settings.fovAxis = dAttackCameraBehaviour::fovAxisFromConsoleValue(g_fovAxis);
    settings.marginH = g_marginHCm     > 0.f ? g_marginHCm     : source->m_marginHCm;
    settings.marginV = g_marginVCm     > 0.f ? g_marginVCm     : source->m_marginVCm;
    settings.minDist = g_minDistanceCm > 0.f ? g_minDistanceCm : source->m_minDistanceCm;
    settings.maxDist = g_maxDistanceCm > 0.f ? g_maxDistanceCm : source->m_maxDistanceCm;
    return settings;
}

bool ASharedIsometricCameraActor::matchesSoloCamera()
{
    return g_matchSolo > 0;
}

void ASharedIsometricCameraActor::reportCameraSight(bool onDemand)
{
    if (!onDemand && !FApp::CanEverRender())
        return;

    // ⛔G-02  docs/SharedIsometricCameraActor-guards.md
    const dAttackCameraBehaviour::OrbitCameraSettings solo = AOGBrawlerUECharacter::orbitCameraSettingsFromCVars();
    const ASharedIsometricCameraActor* camera = g_sightCamera.Get();
    const CameraSightInputs inputs{ solo.boomLengthAtTargetPitch, solo.fovDeg, solo.fovAxis, solo.fovDegAtHorizon, matchesSoloCamera(),
        resolveIsoFramingSettings(camera), viewportAspectRatio() };
    if (!onDemand && g_sightPrinted && sameSightInputs(inputs, g_lastSightInputs))
        return;
    g_sightPrinted = true;
    g_lastSightInputs = inputs;

    const bool haveGroup = camera != nullptr;
    const float groupHalfH = haveGroup ? g_sightGroupHalfH : 0.f;
    const float groupHalfV = haveGroup ? g_sightGroupHalfV : 0.f;
    const int32 players = haveGroup ? g_sightGroupPlayers : 0;
    const dAttackCameraBehaviour::CameraSight sight = dAttackCameraBehaviour::cameraSight(
        solo, inputs.matchSolo, inputs.iso, inputs.aspect, groupHalfH, groupHalfV);
    const float isoHorizontalFovDeg =
        dAttackCameraBehaviour::horizontalFovDeg(sight.iso.fovDeg, sight.iso.fovAxis, inputs.aspect);
    constexpr float kCmToM = 0.01f;
    UE_LOG(LogOGBrawler, Warning,
        TEXT("[Camera.sight] trigger=%s boomM=%.3f soloFovHDeg=%.3f soloFovVDeg=%.3f soloFovHorizonHDeg=%.3f aspect=%.4f reachHM=%.3f reachVM=%.3f ")
        TEXT("matchSolo=%d isoFovHDeg=%.3f marginHM=%.3f marginVM=%.3f players=%d groupHalfHM=%.3f groupHalfVM=%.3f isoDistM=%.3f"),
        onDemand ? TEXT("command") : TEXT("change"),
        sight.soloBoom * kCmToM, sight.soloHorizontalFovDeg, sight.soloVerticalFovDeg, sight.soloHorizontalFovAtHorizonDeg, inputs.aspect,
        sight.soloReach.halfWidth * kCmToM, sight.soloReach.halfHeight * kCmToM,
        sight.matchSolo ? 1 : 0, isoHorizontalFovDeg, sight.iso.marginH * kCmToM, sight.iso.marginV * kCmToM,
        players, groupHalfH * kCmToM, groupHalfV * kCmToM, sight.isoDistance * kCmToM);
}

void ASharedIsometricCameraActor::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    if (!m_owningWorld.IsValid())
        return;

#if OG_PRESENTATION_RECORDER
    const bool recording = presentationRecorderUImpl::active();
    presentationRecord::SharedCamera recorded;
    if (recording)
    {
        recorded.where = presentationRecorderUImpl::place(GetWorld(), presentationRecorderUImpl::tickGroupOf(PrimaryActorTick));
        recorded.deltaSeconds = DeltaSeconds;
        recorded.hasCamera = m_camera != nullptr;
        recorded.fovBefore = m_camera ? m_camera->FieldOfView : 0.f;
        const FRotator rotationBefore = GetActorRotation();
        recorded.rotationBefore = glm::dvec3(rotationBefore.Pitch, rotationBefore.Yaw, rotationBefore.Roll);
        const FVector locationBefore = GetActorLocation();
        recorded.locationBefore = glm::dvec3(locationBefore.X, locationBefore.Y, locationBefore.Z);
        recorded.trackingBefore = m_followTracking;
    }
#endif

    const float deadzone    = g_posDeadzoneCm    > 0.f ? g_posDeadzoneCm    : m_positionDeadzoneCm;
    const float stopCm      = g_posStopCm        > 0.f ? g_posStopCm        : m_positionStopCm;
    const float posLerp     = g_posLerp          > 0.f ? g_posLerp          : m_positionLerpSpeed;

    const float aspect = viewportAspectRatio();

    const brawlerCameraDirector::SharedLens lens = brawlerCameraDirector::sharedLens(
        matchesSoloCamera(), resolveIsoFramingSettings(this), AOGBrawlerUECharacter::orbitCameraSettingsFromCVars(), aspect);
    const dAttackCameraBehaviour::IsoFramingSettings framing = lens.framing;

    const float renderedFovDegrees = lens.renderedFovDegrees;
    if (m_camera && !FMath::IsNearlyEqual(m_camera->FieldOfView, renderedFovDegrees))
    {
        m_camera->FieldOfView = renderedFovDegrees;
    }

    const FRotator targetRotation = resolveIsoRotation(this);
    const bool rotate = !GetActorRotation().Equals(targetRotation, 0.01f);
    if (rotate)
    {
        SetActorRotation(targetRotation);
    }

    TArray<FVector> positions;
    for (TActorIterator<AOGBrawlerUECharacter> it(m_owningWorld.Get()); it; ++it)
    {
        if (it->IsLocallyControlled())
            positions.Add(it->GetActorLocation());
    }

#if OG_PRESENTATION_RECORDER
    if (recording)
    {
        recorded.deadzone = deadzone;
        recorded.stopCm = stopCm;
        recorded.posLerp = posLerp;
        recorded.aspect = aspect;
        recorded.matchSolo = matchesSoloCamera();
        recorded.isoOwn = resolveIsoFramingSettings(this);
        recorded.solo = AOGBrawlerUECharacter::orbitCameraSettingsFromCVars();
        recorded.framing = framing;
        recorded.renderedFov = renderedFovDegrees;
        recorded.fovAfter = m_camera ? m_camera->FieldOfView : 0.f;
        recorded.targetRotation = glm::dvec3(targetRotation.Pitch, targetRotation.Yaw, targetRotation.Roll);
        recorded.rotationSet = rotate;
        for (const FVector& position : positions)
            recorded.positions.emplace_back(position.X, position.Y, position.Z);
    }
#endif

    g_sightCamera = this;
    if (positions.Num() == 0)
    {
        g_sightGroupHalfH = 0.f;
        g_sightGroupHalfV = 0.f;
        g_sightGroupPlayers = 0;
        reportCameraSight(false);
#if OG_PRESENTATION_RECORDER
        if (recording)
            presentationRecorderUImpl::write(recorded);
#endif
        return;
    }

    const brawlerCameraDirector::GroupFraming<cameraMathUImpl::UnrealCameraMath> group =
        brawlerCameraDirector::frameGroup<cameraMathUImpl::UnrealCameraMath>(positions, GetActorQuat(),
            GetActorForwardVector(), GetActorLocation(), m_followTracking, DeltaSeconds, framing, aspect,
            brawlerCameraDirector::SharedFollow{ deadzone, stopCm, posLerp });
    const float halfScreenH = group.halfScreenH;
    const float halfScreenV = group.halfScreenV;
    g_sightGroupHalfH = halfScreenH;
    g_sightGroupHalfV = halfScreenV;
    g_sightGroupPlayers = positions.Num();
    reportCameraSight(false);

    const dAttackCameraBehaviour::FollowStep step = group.step;
    m_followTracking = step.tracking;
    if (step.tracking)
    {
        SetActorLocation(FVector(step.position.x, step.position.y, step.position.z));
    }

#if OG_PRESENTATION_RECORDER
    if (recording)
    {
        const FQuat cameraRot = GetActorQuat();
        recorded.quatXyz = glm::dvec3(cameraRot.X, cameraRot.Y, cameraRot.Z);
        recorded.quatW = cameraRot.W;
        const FVector forward = GetActorForwardVector();
        recorded.forward = glm::dvec3(forward.X, forward.Y, forward.Z);
        recorded.halfScreenH = halfScreenH;
        recorded.halfScreenV = halfScreenV;
        recorded.targetDistance = group.targetDistance;
        recorded.targetLocation = glm::dvec3(group.targetLocation.X, group.targetLocation.Y, group.targetLocation.Z);
        recorded.trackingAfter = step.tracking;
        recorded.locationSet = step.tracking;
        recorded.locationAfter = step.position;
        presentationRecorderUImpl::write(recorded);
    }
#endif
}
