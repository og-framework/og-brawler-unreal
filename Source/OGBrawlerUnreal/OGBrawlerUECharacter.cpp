// SPDX-License-Identifier: BUSL-1.1
// docs/OGBrawlerUECharacter-rationale.md · docs/OGBrawlerUECharacter-guards.md

#include "OGBrawlerUECharacter.h"
#include "OGSimulation/CompilerControl.h"
#include "Engine/LocalPlayer.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/CollisionProfile.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "DVolume/DVolume.h"
#include "DVolume/DVolumeAsset.h"
#include "OGBrawlerUnreal/DShapeUImplementation.h"
#include "OGSimulationUnreal/UEFrameConversion.h"
#include "OGBrawlerUnreal/OGBrawlerInputCollectionComponent.h"
#include "OGBrawlerUnreal/DAttackCircleUImplementation.h"
#include "OGBrawlerUnreal/HumanoidMeshBuilder.h"
#include "OGBrawlerUnreal/SharedIsometricCameraActor.h"
#include "OGBrawlerUnreal/PresentationRecorderUImpl.h"
#include "OGBrawlerUnreal/VizPaletteUImpl.h"
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"
#include "OGBrawler/OGBrawlerLog.h"
#include "OGBrawler/DAttackRadialSequence.h"
#include "OGBrawler/DAttackRadialSimulation.h"
#include "OGBrawler/DAttackMachineSimulationRuntimeTweakables.h"
#include "OGSimulation/DMathUtil.h"
#include "OGSimulation/BodySlotOccupancy.h"
#include "glm/mat4x4.hpp"
#include "glm/ext/matrix_transform.hpp"
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/matrix_transform.hpp>

DEFINE_LOG_CATEGORY(LogTemplateCharacter);

namespace
{
	float g_camMouseSens = 1.f;
	float g_camStickSens = 1.f;
	bool g_camInvertMouseX = false;
	bool g_camInvertMouseY = false;
	bool g_camInvertStickY = false;
	float g_camPitchMinDeg = dAttackCameraBehaviour::kPitchMinDeg;
	float g_camPitchMaxDeg = dAttackCameraBehaviour::kPitchMaxDeg;
	float g_camSlopePitchMinDeg = dAttackCameraBehaviour::kSlopePitchMinDeg;
	float g_camSlopePitchMaxDeg = dAttackCameraBehaviour::kSlopePitchMaxDeg;
	float g_camPullEFoldDeg = dAttackCameraBehaviour::kPullYawDegreesPerEFold;
	float g_camPullMaxDegPerSec = dAttackCameraBehaviour::kPullMaxDegPerSec;
	float g_camPullHoldoffSec = dAttackCameraBehaviour::kVerticalHoldoffSeconds;
	float g_camPullDominanceRatio = dAttackCameraBehaviour::kDominanceRatio;
	float g_camBoomTarget = dAttackCameraBehaviour::kBoomLengthAtTargetPitch;
	float g_camBoomHorizon = dAttackCameraBehaviour::kBoomLengthAtHorizon;
	float g_camFovDeg = dAttackCameraBehaviour::kFovDeg;
	int32 g_camFovAxis = static_cast<int32>(dAttackCameraBehaviour::kFovAxis);
	float g_camFovHorizonDeg = dAttackCameraBehaviour::kFovDegAtHorizon;
	float g_camReturnDegPerSec = dAttackCameraBehaviour::kReturnDegPerSec;
	float g_camSlopeYawDegPerSec = dAttackCameraBehaviour::kSlopeYawDegPerSec;
	float g_camSlopeYawDwellSec = dAttackCameraBehaviour::kSlopeYawDwellSeconds;
	float g_camSlopeYawEaseSec = dAttackCameraBehaviour::kSlopeYawEaseSeconds;
	float g_camSlopeYawAccelDegPerSec2 = dAttackCameraBehaviour::kSlopeYawAccelDegPerSec2;

	FAutoConsoleVariableRef CVarCamMouseSens(TEXT("og.cam.mouseSens"), g_camMouseSens,
		TEXT("Solo camera: mouse look sensitivity multiplier (1 = the og-brawler default)"));
	FAutoConsoleVariableRef CVarCamStickSens(TEXT("og.cam.stickSens"), g_camStickSens,
		TEXT("Solo camera: look stick sensitivity multiplier (1 = the og-brawler default rates)"));
	FAutoConsoleVariableRef CVarCamInvertMouseX(TEXT("og.cam.invertMouseX"), g_camInvertMouseX,
		TEXT("Solo camera: 1 = mouse right turns the view left (the pre-orbit-camera direction)"));
	FAutoConsoleVariableRef CVarCamInvertMouseY(TEXT("og.cam.invertMouseY"), g_camInvertMouseY,
		TEXT("Solo camera: 1 = mouse up looks down"));
	FAutoConsoleVariableRef CVarCamInvertStickY(TEXT("og.cam.invertStickY"), g_camInvertStickY,
		TEXT("Solo camera: 1 = look stick up looks down"));
	FAutoConsoleVariableRef CVarCamPitchMin(TEXT("og.cam.pitchMin"), g_camPitchMinDeg,
		TEXT("Solo camera: smallest pitch in degrees below the horizon (sanitized into [1, 89])"));
	FAutoConsoleVariableRef CVarCamPitchMax(TEXT("og.cam.pitchMax"), g_camPitchMaxDeg,
		TEXT("Solo camera: largest pitch in degrees below the horizon (sanitized into [pitchMin, 89])"));
	FAutoConsoleVariableRef CVarCamSlopePitchMin(TEXT("og.cam.slopePitchMin"), g_camSlopePitchMinDeg,
		TEXT("Solo camera on a followed slope: smallest world pitch in degrees below the horizon that the ground's rise along the view lowers the pitch to; a pitch already below it is kept (sanitized into [1, slopePitchMax])"));
	FAutoConsoleVariableRef CVarCamSlopePitchMax(TEXT("og.cam.slopePitchMax"), g_camSlopePitchMaxDeg,
		TEXT("Solo camera on a followed slope: largest world pitch in degrees below the horizon that the ground's fall along the view raises the pitch to; a pitch already above it is kept (sanitized into [1, 89])"));
	FAutoConsoleVariableRef CVarCamPullEFoldDeg(TEXT("og.cam.pullEFoldDeg"), g_camPullEFoldDeg,
		TEXT("Solo camera: degrees of yaw per e-fold of the pull toward the iso pitch; smaller is stronger (raised to at least 1)"));
	FAutoConsoleVariableRef CVarCamPullMaxDegPerSec(TEXT("og.cam.pullMaxDegPerSec"), g_camPullMaxDegPerSec,
		TEXT("Solo camera: fastest the pull may move the pitch, in degrees per second (0 = no pull)"));
	FAutoConsoleVariableRef CVarCamPullHoldoffSec(TEXT("og.cam.pullHoldoffSec"), g_camPullHoldoffSec,
		TEXT("Solo camera: seconds the pull pauses after a deliberate vertical look (0 = never pauses, also not during vertical look)"));
	FAutoConsoleVariableRef CVarCamPullDominanceRatio(TEXT("og.cam.pullDominanceRatio"), g_camPullDominanceRatio,
		TEXT("Solo camera: weakens the pull on diagonal look; 0 = full pull on any diagonal, 2 = no pull past ~27 degrees off horizontal"));
	FAutoConsoleVariableRef CVarCamBoomTarget(TEXT("og.cam.boomTarget"), g_camBoomTarget,
		TEXT("Solo camera: boom length in cm at or past the iso target pitch (0 or below = the og-brawler default)"));
	FAutoConsoleVariableRef CVarCamBoomHorizon(TEXT("og.cam.boomHorizon"), g_camBoomHorizon,
		TEXT("Solo camera: boom length in cm at the horizon; the length falls linearly to it from the target pitch (0 or below = the og-brawler default)"));
	FAutoConsoleVariableRef CVarCamFov(TEXT("og.cam.fov"), g_camFovDeg,
		TEXT("Solo camera: FOV in degrees on the og.cam.fovAxis axis at or past the iso target pitch (0 or below = the og-brawler default, 40)"));
	FAutoConsoleVariableRef CVarCamFovHorizon(TEXT("og.cam.fovHorizon"), g_camFovHorizonDeg,
		TEXT("Solo camera: FOV in degrees on the og.cam.fovAxis axis at the horizon; the FOV blends linearly to it from og.cam.fov at the target pitch, like the boom (0 or below = the og-brawler default, 58)"));
	FAutoConsoleVariableRef CVarCamFovAxis(TEXT("og.cam.fovAxis"), g_camFovAxis,
		TEXT("Solo camera: the screen axis og.cam.fov spans; 0 = horizontal at every aspect, 1 = the shorter axis (default)"));
	FAutoConsoleVariableRef CVarCamReturnDegPerSec(TEXT("og.cam.returnDegPerSec"), g_camReturnDegPerSec,
		TEXT("Solo camera: with look mode off, degrees per second the camera returns to world up and the iso pitch (0 or below = it holds still, the camera before og-ground-aligned-attacks task 21)"));
	FAutoConsoleVariableRef CVarCamSlopeYawDegPerSec(TEXT("og.cam.slopeYawDegPerSec"), g_camSlopeYawDegPerSec,
		TEXT("Solo camera: with look mode off on a followed slope of 15 to 30.1 degrees, degrees per second the camera turns to face up the slope (0 or below = it keeps its heading)"));
	FAutoConsoleVariableRef CVarCamSlopeYawDwellSec(TEXT("og.cam.slopeYawDwellSec"), g_camSlopeYawDwellSec,
		TEXT("Solo camera: with look mode off, seconds the slope under the brawler must hold steady (its up-slope heading within 10 degrees) before og.cam.slopeYawDegPerSec turns the camera (0 or below = it turns from the first slope frame)"));
	FAutoConsoleVariableRef CVarCamSlopeYawEaseSec(TEXT("og.cam.slopeYawEaseSec"), g_camSlopeYawEaseSec,
		TEXT("Solo camera: with look mode off, the slope turn's ease-out in seconds: it turns at most the remaining angle divided by this per second, up to og.cam.slopeYawDegPerSec (0 or below = no ease-out)"));
	FAutoConsoleVariableRef CVarCamSlopeYawAccelDegPerSec2(TEXT("og.cam.slopeYawAccelDegPerSec2"), g_camSlopeYawAccelDegPerSec2,
		TEXT("Solo camera: with look mode off, degrees per second squared the slope turn speeds up by, from rest (0 or below = it starts at full speed; with og.cam.slopeYawEaseSec 0 too, the constant-rate turn of task 21d)"));

#if OG_PRESENTATION_RECORDER
	void recordSoloCameraSeed(const UWorld* world, const FTickFunction& tick, std::uint32_t owner, const FRotator& isoRotation,
		const dAttackCameraBehaviour::OrbitCameraSettings& settings, const dAttackCameraBehaviour::OrbitCameraState& state)
	{
		presentationRecord::SoloCameraSeed record;
		record.where = presentationRecorderUImpl::place(world, presentationRecorderUImpl::tickGroupOf(tick));
		record.owner = owner;
		record.isoPitchDeg = isoRotation.Pitch;
		record.isoYawDeg = isoRotation.Yaw;
		record.settings = settings;
		record.state = state;
		presentationRecorderUImpl::write(record);
	}

	void recordSoloCameraIntegrate(const UWorld* world, const FTickFunction& tick, std::uint32_t owner, float deltaSeconds,
		const glm::vec2& lookUnits, bool invertMouseX, const glm::vec2& aimStick, bool blockLook,
		const std::optional<BrawlerVizGround>& ground, const glm::vec3& groundUp, const FRotator& isoRotation,
		const dAttackCameraBehaviour::OrbitCameraSettings& settings, const dAttackCameraBehaviour::OrbitCameraInput& input,
		const dAttackCameraBehaviour::OrbitCameraState& before, const dAttackCameraBehaviour::OrbitCameraState& after)
	{
		presentationRecord::SoloCameraIntegrate record;
		record.where = presentationRecorderUImpl::place(world, presentationRecorderUImpl::tickGroupOf(tick));
		record.owner = owner;
		record.deltaSeconds = deltaSeconds;
		record.lookUnits = lookUnits;
		record.invertMouseX = invertMouseX;
		record.aimStick = aimStick;
		record.blockLook = blockLook;
		record.groundKnown = ground.has_value();
		record.guardUpSim = ground.has_value() ? ground->guardUp : glm::vec3(0.f);
		record.groundSupportedRaw = ground.has_value() && ground->supported;
		record.groundUpUe = groundUp;
		record.isoPitchDeg = isoRotation.Pitch;
		record.isoYawDeg = isoRotation.Yaw;
		record.settings = settings;
		record.input = input;
		record.before = before;
		record.after = after;
		presentationRecorderUImpl::write(record);
	}

	void recordSoloCameraBoom(const UWorld* world, const FTickFunction& tick, std::uint32_t owner, float targetPitchDeg,
		float aspect, const dAttackCameraBehaviour::OrbitCameraSettings& settings,
		const dAttackCameraBehaviour::OrbitCameraState& state, const FRotator& rotation, float armLength, float fovBefore,
		float fovRendered, float fovAfter)
	{
		presentationRecord::SoloCameraBoom record;
		record.where = presentationRecorderUImpl::place(world, presentationRecorderUImpl::tickGroupOf(tick));
		record.owner = owner;
		record.targetPitchDeg = targetPitchDeg;
		record.aspect = aspect;
		record.settings = settings;
		record.state = state;
		record.rotation = glm::dvec3(rotation.Pitch, rotation.Yaw, rotation.Roll);
		record.armLength = armLength;
		record.fovBefore = fovBefore;
		record.fovRendered = fovRendered;
		record.fovAfter = fovAfter;
		presentationRecorderUImpl::write(record);
	}
#endif
}

dAttackCameraBehaviour::OrbitCameraSettings AOGBrawlerUECharacter::orbitCameraSettingsFromCVars()
{
	dAttackCameraBehaviour::OrbitCameraSettings settings;
	settings.mouseSens = g_camMouseSens;
	settings.stickSens = g_camStickSens;
	settings.invertMouseY = g_camInvertMouseY;
	settings.invertStickY = g_camInvertStickY;
	settings.pitchMinDeg = g_camPitchMinDeg;
	settings.pitchMaxDeg = g_camPitchMaxDeg;
	settings.slopePitchMinDeg = g_camSlopePitchMinDeg;
	settings.slopePitchMaxDeg = g_camSlopePitchMaxDeg;
	settings.pullYawDegreesPerEFold = g_camPullEFoldDeg;
	settings.pullMaxDegPerSec = g_camPullMaxDegPerSec;
	settings.verticalHoldoffSeconds = g_camPullHoldoffSec;
	settings.dominanceRatio = g_camPullDominanceRatio;
	if (g_camBoomTarget > 0.f)
		settings.boomLengthAtTargetPitch = g_camBoomTarget;
	if (g_camBoomHorizon > 0.f)
		settings.boomLengthAtHorizon = g_camBoomHorizon;
	if (g_camFovDeg > 0.f)
		settings.fovDeg = g_camFovDeg;
	settings.fovAxis = dAttackCameraBehaviour::fovAxisFromConsoleValue(g_camFovAxis);
	if (g_camFovHorizonDeg > 0.f)
		settings.fovDegAtHorizon = g_camFovHorizonDeg;
	settings.returnDegPerSec = g_camReturnDegPerSec;
	settings.slopeYawDegPerSec = g_camSlopeYawDegPerSec;
	settings.slopeYawDwellSeconds = g_camSlopeYawDwellSec;
	settings.slopeYawEaseSeconds = g_camSlopeYawEaseSec;
	settings.slopeYawAccelDegPerSec2 = g_camSlopeYawAccelDegPerSec2;
	return settings;
}

OGSIM_OPTIMIZE_OFF

AOGBrawlerUECharacter::AOGBrawlerUECharacter()
	: m_attackTimer(0.f)
	, m_attackSegments(8)
	, m_innerRadius(100.f)
	, m_outerRadius(300.f)
	, m_currentAttackAngle(0.f)
	, m_offsetWithSegmentHalf(false)
	, m_forwardRangeMultiplier(1.f)
{

	glm::mat4x4 sphereTransform(glm::identity<glm::mat4x4>());
	m_volumeAssets.emplace_back(DSphereAsset{ 1.f });
	DVolumeCreationParams volumeCreationParams;
	volumeCreationParams.assets.push_back({ &m_volumeAssets[0], sphereTransform });

	DVolume<DShapeUImplementation> volume(volumeCreationParams);

	// ⛔G-02  docs/OGBrawlerUECharacter-guards.md
	CapsuleComponent = CreateDefaultSubobject<UCapsuleComponent>(TEXT("CollisionCylinder"));
	// ⛔G-01  docs/OGBrawlerUECharacter-guards.md
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);
	GetCapsuleComponent()->SetCollisionProfileName(UCollisionProfile::Pawn_ProfileName);
	GetCapsuleComponent()->CanCharacterStepUpOn = ECB_No;
	GetCapsuleComponent()->SetShouldUpdatePhysicsVolume(true);
	GetCapsuleComponent()->SetCanEverAffectNavigation(false);
	GetCapsuleComponent()->bDynamicObstacle = true;
	RootComponent = GetCapsuleComponent();
	
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;
	// ⛔G-03  docs/OGBrawlerUECharacter-guards.md

	CapsulePhysicalMaterial = CreateDefaultSubobject<UPhysicalMaterial>(TEXT("BrawlerCapsulePhysMat"));
	CapsulePhysicalMaterial->Friction = 0.f;
	CapsulePhysicalMaterial->Restitution = 0.f;
	// ⛔G-17  docs/OGBrawlerUECharacter-guards.md

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = dAttackCameraBehaviour::kBoomLengthAtTargetPitch;
	CameraBoom->bUsePawnControlRotation = false;
	CameraBoom->SetUsingAbsoluteRotation(true);

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
	FollowCamera->bOverrideAspectRatioAxisConstraint = true;
	FollowCamera->AspectRatioAxisConstraint = AspectRatio_MaintainXFOV;

	m_cameraAxis = CreateDefaultSubobject<USphereComponent>(TEXT("CameraAxis"));
	m_cameraAxis->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	m_cameraAxis->SetSimulatePhysics(true);
	m_cameraAxis->SetSphereRadius(30.f);
	m_cameraAxis->SetVisibility(true);
	m_cameraAxis->SetEnableGravity(false);

	BrawlerSimulatable = CreateDefaultSubobject<UOGBrawlerSimulatableComponent>(TEXT("BrawlerSimulatable"));
	InputCollection = CreateDefaultSubobject<UOGBrawlerInputCollectionComponent>(TEXT("InputCollection"));

	this->NetUpdateFrequency = 60.0f;
	this->MinNetUpdateFrequency = 60.0f;

	// ⛔G-05  docs/OGBrawlerUECharacter-guards.md
	this->SetReplicateMovement(false);

	this->bAlwaysRelevant = true;

	this->NetCullDistanceSquared = 10000.f* 10000.f;

	HumanoidMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("HumanoidMesh"));
	HumanoidMesh->SetupAttachment(RootComponent);
	// ⛔G-06  docs/OGBrawlerUECharacter-guards.md
	static constexpr float kRideHeightMirror = 10.f;
	HumanoidMesh->SetRelativeLocation(FVector(
		0.f, 0.f, -(GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight() + kRideHeightMirror)));
	HumanoidMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HumanoidMesh->SetGenerateOverlapEvents(false);

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BasicShapeMat(
		TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (BasicShapeMat.Succeeded())
	{
		HumanoidBaseMaterial = BasicShapeMat.Object;
	}

	m_humanoidViz = humanoidVisualizationDefaults::buildDefault();
}

void AOGBrawlerUECharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	GetCapsuleComponent()->SetPhysMaterialOverride(CapsulePhysicalMaterial);
	RebuildHumanoidMesh();
}

void AOGBrawlerUECharacter::RebuildHumanoidMesh()
{
	static constexpr int32 LatSegs = 12;
	static constexpr int32 LonSegs = 16;

	UMaterialInterface* defaultMat = HumanoidBaseMaterial
		? HumanoidBaseMaterial
		: UMaterial::GetDefaultMaterial(MD_Surface);

	auto createSection = [this, defaultMat](int32 section, const HumanoidMeshBuilder::SectionGeometry& geo)
	{
		HumanoidMesh->CreateMeshSection_LinearColor(
			section,
			geo.vertices,
			geo.triangles,
			geo.normals,
			geo.uvs,
			geo.vertexColors,
			geo.tangents,
			/*bCreateCollision=*/false);
		HumanoidMesh->SetMaterial(section, defaultMat);
	};

	{
		HumanoidMeshBuilder::SectionGeometry geo;
		HumanoidMeshBuilder::buildEllipsoidSection(m_humanoidViz.head, LatSegs, LonSegs, geo);
		createSection(0, geo);
	}
	{
		HumanoidMeshBuilder::SectionGeometry geo;
		HumanoidMeshBuilder::buildEllipsoidSection(m_humanoidViz.torso, LatSegs, LonSegs, geo);
		createSection(1, geo);
	}
	{
		HumanoidMeshBuilder::SectionGeometry geo;
		HumanoidMeshBuilder::buildEllipsoidSection(m_humanoidViz.legs, LatSegs, LonSegs, geo);
		createSection(2, geo);
	}

	// ⛔G-07  docs/OGBrawlerUECharacter-guards.md
	ApplyBrawlerColor();
}

void AOGBrawlerUECharacter::BeginPlay()
{
	Super::BeginPlay();

	InputCollection->addInputMappingContextForController(Controller);
}

FLinearColor AOGBrawlerUECharacter::GetBrawlerColor() const
{
	return vizPaletteUImpl::brawlerColor(GetSimCharacterId());
}

void AOGBrawlerUECharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	// ⛔G-09  docs/OGBrawlerUECharacter-guards.md
	DOREPLIFETIME(AOGBrawlerUECharacter, RingoutScore);

	// ⛔G-10  docs/OGBrawlerUECharacter-guards.md
	DOREPLIFETIME(AOGBrawlerUECharacter, SimCharacterIdValue);
}

void AOGBrawlerUECharacter::OnRep_SimCharacterIdValue()
{
	ApplyBrawlerColor();
}

void AOGBrawlerUECharacter::OnRep_RingoutScore()
{
	// ⛔G-11  docs/OGBrawlerUECharacter-guards.md
	OGBLOG_G("[Warning][Ringout.score.client] id=%u score=%d",
		toStorageKey(GetSimCharacterId()), static_cast<int>(RingoutScore));
}

SimCharacterId AOGBrawlerUECharacter::GetSimCharacterId() const
{
	static_assert(std::is_same_v<decltype(SimCharacterIdValue), std::underlying_type_t<SimCharacterId>>,
		"SimCharacterIdValue is the replicated carrier of SimCharacterId and must be exactly its "
		"underlying byte, or the cast below narrows or widens the id on its way off the wire.");
	return static_cast<SimCharacterId>(SimCharacterIdValue);
}

void AOGBrawlerUECharacter::SetAuthoritativeSimCharacterId(SimCharacterId NewId)
{
	checkf(HasAuthority(),
		TEXT("SetAuthoritativeSimCharacterId called on a non-authority peer. The id is assigned only ")
		TEXT("by the authority's BrawlerRosterUImpl::allocateSimCharacterId; a client learns it ")
		TEXT("through replication of SimCharacterIdValue."));
	checkf(NewId != SimCharacterId::None,
		TEXT("SetAuthoritativeSimCharacterId called with SimCharacterId::None; 0 means 'no character' ")
		TEXT("and is never assigned."));
	checkf(SimCharacterIdValue == 0u,
		TEXT("SetAuthoritativeSimCharacterId: this character already holds id=%u and was handed id=%u. ")
		TEXT("A character's simulation id is assigned once and never changes (SimCharacterId G-01)."),
		static_cast<unsigned int>(SimCharacterIdValue), toStorageKey(NewId));
	SimCharacterIdValue = static_cast<uint8>(NewId);
	// ⛔G-22  docs/OGBrawlerUECharacter-guards.md
	ApplyBrawlerColor();
}

void AOGBrawlerUECharacter::SetAuthoritativeRingoutScore(int32 NewScore)
{
	checkf(HasAuthority(),
		TEXT("SetAuthoritativeRingoutScore called on a non-authority peer (id=%u). The score ")
		TEXT("is pushed only on the authority, from the session's onPostPhysicsStep on the game thread, by ")
		TEXT("BrawlerSessionGameUImpl::presentAuthoritySlice (the runner's presentation snapshot); a client learns it ")
		TEXT("through OnRep_RingoutScore."),
		toStorageKey(GetSimCharacterId()));

	if (RingoutScore == NewScore)
		return;

	RingoutScore = NewScore;
	// ⛔G-12  docs/OGBrawlerUECharacter-guards.md

}

void AOGBrawlerUECharacter::ApplyBrawlerColor()
{
	if (HumanoidMesh == nullptr) return;

	if (HumanoidColorMID == nullptr)
	{
		UMaterialInterface* baseMat = HumanoidBaseMaterial
			? HumanoidBaseMaterial
			: UMaterial::GetDefaultMaterial(MD_Surface);
		HumanoidColorMID = UMaterialInstanceDynamic::Create(baseMat, this);
		if (HumanoidColorMID == nullptr) return;
	}

	// ⛔G-13  docs/OGBrawlerUECharacter-guards.md
	HumanoidColorMID->SetVectorParameterValue(TEXT("Color"), GetBrawlerColor());

	const int32 sectionCount = HumanoidMesh->GetNumSections();
	for (int32 section = 0; section < sectionCount; ++section)
	{
		HumanoidMesh->SetMaterial(section, HumanoidColorMID);
	}
}

void AOGBrawlerUECharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	InputCollection->addInputMappingContextForController(NewController);
}

void AOGBrawlerUECharacter::OnRep_Controller()
{
	Super::OnRep_Controller();

	InputCollection->addInputMappingContextForController(Controller);
}

void AOGBrawlerUECharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	InputCollection->initializeTranslator();

	// ⛔G-16  docs/OGBrawlerUECharacter-guards.md
	InputCollection->addInputMappingContextForController(Controller);

	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent)) {
		InputCollection->setupBindings(EnhancedInputComponent);
		m_inputComponent = EnhancedInputComponent;

	}
	else
	{
		UE_LOG(LogTemplateCharacter, Error, TEXT("'%s' Failed to find an Enhanced Input component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void AOGBrawlerUECharacter::seedCameraBoomAtIsoRotation()
{
	const dAttackCameraBehaviour::OrbitCameraSettings settings = orbitCameraSettingsFromCVars();
	const FRotator isoRotation = ASharedIsometricCameraActor::resolveIsoRotation();
	m_cameraState = dAttackCameraBehaviour::seedFromUERotation(isoRotation.Pitch, isoRotation.Yaw, settings);
#if OG_PRESENTATION_RECORDER
	if (presentationRecorderUImpl::active())
		recordSoloCameraSeed(GetWorld(), PrimaryActorTick, toStorageKey(GetSimCharacterId()), isoRotation, settings, m_cameraState);
#endif
	m_cameraBoomSeeded = true;
	applyCameraStateToBoom(dAttackCameraBehaviour::pitchDegFromUEPitchDegrees(isoRotation.Pitch, settings), settings);
}

void AOGBrawlerUECharacter::applyCameraStateToBoom(
	float targetPitchDeg, const dAttackCameraBehaviour::OrbitCameraSettings& settings)
{
#if OG_PRESENTATION_RECORDER
	const float recordedFovBefore = FollowCamera->FieldOfView;
#endif
	const dAttackCameraBehaviour::WorldView view = dAttackCameraBehaviour::worldView(m_cameraState, settings);
	const FRotator boomRotation(-view.pitchDeg, view.yawDeg, 0.f);
	CameraBoom->SetWorldRotation(boomRotation);
	CameraBoom->TargetArmLength = dAttackCameraBehaviour::boomLength(m_cameraState.pitchDeg, targetPitchDeg, settings);
	const float aspect = ASharedIsometricCameraActor::viewportAspectRatio();
	const float renderedFovDeg = dAttackCameraBehaviour::horizontalFovDeg(
		dAttackCameraBehaviour::fovAtPitch(m_cameraState.pitchDeg, targetPitchDeg, settings), settings.fovAxis, aspect);
	if (!FMath::IsNearlyEqual(FollowCamera->FieldOfView, renderedFovDeg))
		FollowCamera->SetFieldOfView(renderedFovDeg);
#if OG_PRESENTATION_RECORDER
	if (presentationRecorderUImpl::active())
	{
		recordSoloCameraBoom(GetWorld(), PrimaryActorTick, toStorageKey(GetSimCharacterId()), targetPitchDeg, aspect, settings,
			m_cameraState, boomRotation, CameraBoom->TargetArmLength, recordedFovBefore, renderedFovDeg,
			FollowCamera->FieldOfView);
	}
#endif
}

void AOGBrawlerUECharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	InputCollection->updateGameThreadCache();

	const glm::vec2 lookUnits = InputCollection->consumeLookStick();

	if (!m_cameraBoomSeeded && IsLocallyControlled())
	{
		seedCameraBoomAtIsoRotation();
	}

	if (m_cameraBoomSeeded)
	{
		const dAttackCameraBehaviour::OrbitCameraSettings settings = orbitCameraSettingsFromCVars();
		const FRotator isoRotation = ASharedIsometricCameraActor::resolveIsoRotation();
		const float targetPitchDeg = dAttackCameraBehaviour::pitchDegFromUEPitchDegrees(isoRotation.Pitch, settings);
		const float mouseXSign = g_camInvertMouseX ? -1.f : 1.f;
		const glm::vec2 aimStick = InputCollection->getAimStick();
		const std::optional<BrawlerVizGround> ground = BrawlerSimulatable->vizGround();
		const glm::vec3 groundUp = ground.has_value()
			? ueNative::toGlm(ueFrame::directionToUe(ground->guardUp))
			: dAttackCameraBehaviour::kCameraUp;
		const bool groundSupported = ground.has_value() && ground->supported;
		const glm::vec3 targetUp = dAttackCameraBehaviour::cameraTargetUp(groundUp, groundSupported);
		// ⛔G-19  docs/OGBrawlerUECharacter-guards.md
		const dAttackCameraBehaviour::OrbitCameraInput input{ InputCollection->getBlockLook(),
			glm::vec2(mouseXSign * lookUnits.x, lookUnits.y), glm::vec2(aimStick.x, -aimStick.y), targetPitchDeg, targetUp,
			groundUp, groundSupported, dAttackCameraBehaviour::yawDegFromUEYawDegrees(isoRotation.Yaw) };
#if OG_PRESENTATION_RECORDER
		const dAttackCameraBehaviour::OrbitCameraState recordedBefore = m_cameraState;
#endif
		m_cameraState = dAttackCameraBehaviour::integrate(DeltaSeconds, input, settings, m_cameraState);
#if OG_PRESENTATION_RECORDER
		if (presentationRecorderUImpl::active())
		{
			recordSoloCameraIntegrate(GetWorld(), PrimaryActorTick, toStorageKey(GetSimCharacterId()), DeltaSeconds, lookUnits,
				g_camInvertMouseX, aimStick, input.lookHeld, ground, groundUp, isoRotation, settings, input, recordedBefore,
				m_cameraState);
		}
#endif
		applyCameraStateToBoom(targetPitchDeg, settings);
		ASharedIsometricCameraActor::reportCameraSight(false);
	}

#if OG_PRESENTATION_RECORDER
	if (m_cameraBoomSeeded && Controller != nullptr && Controller == GetWorld()->GetFirstPlayerController())
		presentationRecorderUImpl::tickInputScript(GetWorld());
#endif

	{
		glm::vec3 worldAimDirection = InputCollection->buildAimDirection();

		glm::vec3 tmpAimInput = simFrame::kForward;
		if (InputCollection->hasInputComponent())
			tmpAimInput = worldAimDirection;

		glm::mat4 humanoidAimRotationMatrix;
		constexpr glm::vec3 humanoidDefaultForward(0.f, 1.f, 0.f);
		constexpr glm::vec3 humanoidTurnAxis(0.f, 0.f, 1.f);
		constexpr float kMinHumanoidFacingHorizontalLength = 1e-3f;
		const glm::vec3 ueAim = ueNative::toGlm(ueFrame::directionToUe(tmpAimInput));
		const glm::vec3 ueHorizontalAim(ueAim.x, ueAim.y, 0.f);
		const float ueHorizontalAimLength = glm::length(ueHorizontalAim);
		const glm::vec3 humanoidFacing = ueHorizontalAimLength > kMinHumanoidFacingHorizontalLength
			? ueHorizontalAim / ueHorizontalAimLength
			: humanoidDefaultForward;
		dMathUtil::getRotationMatrix(humanoidDefaultForward, humanoidFacing, humanoidTurnAxis, humanoidAimRotationMatrix);
		HumanoidMesh->SetWorldRotation(ueNative::toFTransform(humanoidAimRotationMatrix).GetRotation());
	}

	if(!InputCollection->hasInputComponent())
		DrawDebugSphere(GetWorld(), GetCapsuleComponent()->GetComponentTransform().GetTranslation() + FVector(0.f, 0.f, 100.f), 10, 10, FColor::Green);

}

void AOGBrawlerUECharacter::Attack(const FInputActionValue& Value)
{
	GEngine->AddOnScreenDebugMessage(-1, 15.0f, FColor::Yellow, FString::Printf(TEXT("attack!")));

}

OGSIM_OPTIMIZE_ON