// SPDX-License-Identifier: BUSL-1.1
// docs/OGBrawlerInputCollectionComponent-rationale.md · docs/OGBrawlerInputCollectionComponent-guards.md

#include "OGBrawlerInputCollectionComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerController.h"
#include "Engine/LocalPlayer.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "OGBrawler/InputMapping/AimPlane.h"
#include "OGBrawler/InputMapping/ControlModeTexts.h"
#include "OGBrawler/InputMapping/GameInputMapping.h"
#include "OGBrawler/InputMapping/StickRouting.h"
#include "OGBrawlerUnreal/ControlsHudUImpl.h"
#include "OGBrawlerUnreal/OGBrawlerUECharacter.h"
#include "OGBrawlerUnreal/OGBrawlerSimulationManager.h"
#include "OGSimulationUnreal/UEFrameConversion.h"
#include "OGBrawler/DAttackMachineSimulationRuntimeTweakables.h"
#include "OGSimulation/DMathUtil.h"
#include "OGBrawler/BrawlerProjectileSimulation.h"
#include "OGBrawler/BrawlerInputPackaging.h"
#include "OGBrawler/BrawlerMotionMatching.h"
#include "OGBrawler/InputSequence/InputSequence.h"
#include "OGBrawler/InputSequence/GameMotions.h"

#include <optional>

UOGBrawlerInputCollectionComponent::UOGBrawlerInputCollectionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UOGBrawlerInputCollectionComponent::initializeTranslator()
{
	m_inputTranslator.initialize(GetOwner(), dInput::gameMapping::buildDefaultContext());
}

void UOGBrawlerInputCollectionComponent::addInputMappingContextForController(AController* InController)
{
	APlayerController* pc = Cast<APlayerController>(InController);
	if (pc == nullptr) return;
	UEnhancedInputLocalPlayerSubsystem* subsystem =
		ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(pc->GetLocalPlayer());
	if (subsystem == nullptr) return;
	m_inputTranslator.addToSubsystem(subsystem, 0);
}

void UOGBrawlerInputCollectionComponent::setupBindings(UEnhancedInputComponent* ic)
{
	m_input.setBound(ic != nullptr);

	UInputAction* MoveAction        = m_inputTranslator.getAction(dInput::gameMapping::Move);
	UInputAction* MoveStickAction   = m_inputTranslator.getAction(dInput::gameMapping::MoveStick);
	UInputAction* AimAction         = m_inputTranslator.getAction(dInput::gameMapping::Aim);
	UInputAction* LookAction        = m_inputTranslator.getAction(dInput::gameMapping::Look);
	UInputAction* BlockLookAction   = m_inputTranslator.getAction(dInput::gameMapping::BlockLook);
	UInputAction* HoldGuardAction   = m_inputTranslator.getAction(dInput::gameMapping::HoldGuard);
	UInputAction* LeftAttackAction  = m_inputTranslator.getAction(dInput::gameMapping::LeftAttack);
	UInputAction* RightAttackAction = m_inputTranslator.getAction(dInput::gameMapping::RightAttack);
	UInputAction* SetSchemeCameraRelativeAction  = m_inputTranslator.getAction(dInput::gameMapping::SetSchemeCameraRelative);
	UInputAction* SetSchemeAimRelativeAction     = m_inputTranslator.getAction(dInput::gameMapping::SetSchemeAimRelative);
	UInputAction* SetSchemeMoveRelativeAimAction = m_inputTranslator.getAction(dInput::gameMapping::SetSchemeMoveRelativeAim);
	UInputAction* SetSchemeAimRelativeSwappedAction = m_inputTranslator.getAction(dInput::gameMapping::SetSchemeAimRelativeSwapped);
	UInputAction* ToggleControlsLegendAction = m_inputTranslator.getAction(dInput::gameMapping::ToggleControlsLegend);

	ic->BindAction(MoveAction,        ETriggerEvent::Triggered,  this, &UOGBrawlerInputCollectionComponent::onMove);
	ic->BindAction(MoveAction,        ETriggerEvent::Completed,  this, &UOGBrawlerInputCollectionComponent::onMove);
	ic->BindAction(MoveStickAction,   ETriggerEvent::Triggered,  this, &UOGBrawlerInputCollectionComponent::onMoveStick);
	ic->BindAction(MoveStickAction,   ETriggerEvent::Completed,  this, &UOGBrawlerInputCollectionComponent::onMoveStick);
	ic->BindAction(AimAction,         ETriggerEvent::Triggered,  this, &UOGBrawlerInputCollectionComponent::onAim);
	// ⛔G-02  docs/OGBrawlerInputCollectionComponent-guards.md
	ic->BindAction(AimAction,         ETriggerEvent::Completed,  this, &UOGBrawlerInputCollectionComponent::onAim);
	ic->BindAction(LookAction,        ETriggerEvent::Triggered,  this, &UOGBrawlerInputCollectionComponent::onLook);
	ic->BindAction(LookAction,        ETriggerEvent::None,       this, &UOGBrawlerInputCollectionComponent::onLook);
	// ⛔G-03  docs/OGBrawlerInputCollectionComponent-guards.md
	ic->BindAction(BlockLookAction,   ETriggerEvent::Started,    this, &UOGBrawlerInputCollectionComponent::onBlockLook);
	ic->BindAction(HoldGuardAction,   ETriggerEvent::Triggered,  this, &UOGBrawlerInputCollectionComponent::onHoldGuard);
	ic->BindAction(HoldGuardAction,   ETriggerEvent::Completed,  this, &UOGBrawlerInputCollectionComponent::onHoldGuard);
	ic->BindAction(LeftAttackAction,  ETriggerEvent::Triggered,  this, &UOGBrawlerInputCollectionComponent::onLeftAttack);
	ic->BindAction(LeftAttackAction,  ETriggerEvent::Completed,  this, &UOGBrawlerInputCollectionComponent::onLeftAttack);
	ic->BindAction(RightAttackAction, ETriggerEvent::Triggered,  this, &UOGBrawlerInputCollectionComponent::onRightAttack);
	ic->BindAction(RightAttackAction, ETriggerEvent::Completed,  this, &UOGBrawlerInputCollectionComponent::onRightAttack);
	ic->BindAction(SetSchemeCameraRelativeAction,  ETriggerEvent::Started, this, &UOGBrawlerInputCollectionComponent::onSetSchemeCameraRelative);
	ic->BindAction(SetSchemeAimRelativeAction,     ETriggerEvent::Started, this, &UOGBrawlerInputCollectionComponent::onSetSchemeAimRelative);
	ic->BindAction(SetSchemeMoveRelativeAimAction, ETriggerEvent::Started, this, &UOGBrawlerInputCollectionComponent::onSetSchemeMoveRelativeAim);
	ic->BindAction(SetSchemeAimRelativeSwappedAction, ETriggerEvent::Started, this, &UOGBrawlerInputCollectionComponent::onSetSchemeAimRelativeSwapped);
	ic->BindAction(ToggleControlsLegendAction, ETriggerEvent::Started, this, &UOGBrawlerInputCollectionComponent::onToggleControlsLegend);
}

namespace
{
	glm::dvec3 toAimPlaneVector(const FVector& v)
	{
		return glm::dvec3(v.X, v.Y, v.Z);
	}

	glm::vec3 aimOffsetToSim(const glm::dvec3& offset)
	{
		return ueFrame::directionToSim(FVector(offset.x, offset.y, offset.z));
	}

	struct UeAimFrame
	{
		static glm::dvec3 planeNormalOf(const glm::vec3& up) { return toAimPlaneVector(ueFrame::directionToUe(up)); }
		static glm::dvec3 worldUpPlaneNormal() { return toAimPlaneVector(FVector(0.f, 0.f, 1.f)); }
		static glm::vec3 aimOffsetToSim(const glm::dvec3& offset) { return ::aimOffsetToSim(offset); }
	};

	static_assert(dInput::stickRouting::kMinMoveReferenceLength == KINDA_SMALL_NUMBER,
		"stickRouting::kMinMoveReferenceLength replaced KINDA_SMALL_NUMBER in buildAimDirection's MoveRelativeAim "
		"reference test (og-brawler-swapped-aim-hold task 1); the two must stay equal.");

	glm::vec3 checkUnitAim(const glm::vec3& aim)
	{
#if !UE_BUILD_SHIPPING
		const float aimLength = glm::length(aim);
		ensureMsgf(FMath::Abs(aimLength - 1.f) <= 1e-3f,
			TEXT("buildAimDirection returned a non-unit aim (%f, %f, %f), length %f"),
			aim.x, aim.y, aim.z, aimLength);
#endif
		return aim;
	}
} // namespace

void UOGBrawlerInputCollectionComponent::updateGameThreadCache()
{
	AOGBrawlerUECharacter* ch = Cast<AOGBrawlerUECharacter>(GetOwner());
	if (ch == nullptr)
		return;

	const double sampledSeconds = inputSampledStamp();

	refreshGameThreadCaches(*ch);

	m_input.stageSample(sampledSeconds, brawlerInputCollection::loadRoutingSettings());
	if (m_input.liveSample().hasInputComponent)
		checkUnitAim(*m_input.liveSample().lastAim);
}

void UOGBrawlerInputCollectionComponent::publishSample()
{
	checkf(IsInGameThread(),
		TEXT("UOGBrawlerInputCollectionComponent::publishSample runs on the game thread only: the input-sample ")
		TEXT("TripleBuffer has one producer, and the staged sample is the game thread's (og-input-latency P5-15)."));
	m_input.publishSample();
}

void UOGBrawlerInputCollectionComponent::refreshGameThreadCaches(AOGBrawlerUECharacter& characterRef)
{
	AOGBrawlerUECharacter* ch = &characterRef;

	if (const APlayerController* pc = Cast<APlayerController>(ch->GetController()))
	{
		if (pc->PlayerCameraManager != nullptr)
			m_input.setCamForward(ueFrame::directionToSim(pc->PlayerCameraManager->GetCameraRotation().Vector()));
		else
			m_input.setCamForward(ueFrame::directionToSim(ch->GetFollowCamera()->GetForwardVector()));
	}
	else
	{
		m_input.setCamForward(ueFrame::directionToSim(ch->GetFollowCamera()->GetForwardVector()));
	}

	APlayerController* pc = Cast<APlayerController>(ch->GetController());
	if (pc == nullptr)
	{
		m_input.setMouseAim(glm::vec3(0.f, 0.f, 0.f));
		return;
	}

	const bool blockLook = m_input.liveSample().blockLook;
	pc->SetShowMouseCursor(!blockLook);

	if (blockLook)
	{
		m_input.setMouseAim(glm::vec3(0.f, 0.f, 0.f));
		return;
	}

	const ULocalPlayer* const localPlayer = pc->GetLocalPlayer();
	float cursorX = 0.f;
	float cursorY = 0.f;
	// ⛔G-04  docs/OGBrawlerInputCollectionComponent-guards.md
	if (localPlayer != nullptr && localPlayer->IsPrimaryPlayer() && pc->GetMousePosition(cursorX, cursorY))
		m_input.noteCursor(glm::vec2(cursorX, cursorY));

	FVector worldLocation = FVector::ZeroVector;
	FVector worldDirection = FVector::ZeroVector;
	const bool cursorRayFound = pc->DeprojectMousePositionToWorld(worldLocation, worldDirection);

	const UOGBrawlerSimulatableComponent* const simulatable = ch->getBrawlerSimulatable();
	const std::optional<BrawlerVizGround> ground =
		simulatable != nullptr ? simulatable->vizGround() : std::optional<BrawlerVizGround>();
	const FVector planePoint  = ch->GetCapsuleComponent()->GetComponentTransform().GetTranslation();
	// ⛔G-05  docs/OGBrawlerInputCollectionComponent-guards.md
	m_input.setMouseAim(brawlerInputCollection::mouseAimFromCursorRay<UeAimFrame>(cursorRayFound,
		toAimPlaneVector(worldLocation), toAimPlaneVector(worldDirection), toAimPlaneVector(planePoint),
		ground.has_value() ? std::optional<glm::vec3>(ground->guardUp) : std::optional<glm::vec3>()));
}

glm::vec2 UOGBrawlerInputCollectionComponent::getMoveStick() const
{
	return brawlerInputCollection::SampleReads{ m_input.liveSample(), brawlerInputCollection::loadRoutingSettings() }
		.getMoveStick();
}

glm::vec2 UOGBrawlerInputCollectionComponent::getAimStick() const
{
	return brawlerInputCollection::SampleReads{ m_input.liveSample(), brawlerInputCollection::loadRoutingSettings() }
		.getAimStick();
}

glm::vec3 UOGBrawlerInputCollectionComponent::buildAimDirection() const
{
	return checkUnitAim(brawlerInputCollection::SampleReads{ m_input.liveSample(),
		brawlerInputCollection::loadRoutingSettings() }.buildAimDirection());
}

glm::vec3 UOGBrawlerInputCollectionComponent::buildMoveDirectionWorld() const
{
	return brawlerInputCollection::SampleReads{ m_input.liveSample(), brawlerInputCollection::loadRoutingSettings() }
		.buildMoveDirectionWorld();
}

glm::vec3 UOGBrawlerInputCollectionComponent::getInputDirectionInCameraSpace(const glm::vec3& camForward, const glm::vec3& inputDirection)
{
	return dInput::stickRouting::cameraRelativeDirection(camForward, inputDirection);
}

void UOGBrawlerInputCollectionComponent::onMove(const FInputActionValue& Value)
{
	const FVector2D v = Value.Get<FVector2D>();
	// ⛔G-01  docs/OGBrawlerInputCollectionComponent-guards.md
	const APawn* ch = Cast<APawn>(GetOwner());
	const APlayerController* pc = ch ? Cast<APlayerController>(ch->GetController()) : nullptr;
	std::optional<bool> dpadMoveDown;
	if (pc != nullptr)
		dpadMoveDown =
			pc->IsInputKeyDown(EKeys::Gamepad_DPad_Up) || pc->IsInputKeyDown(EKeys::Gamepad_DPad_Down) ||
			pc->IsInputKeyDown(EKeys::Gamepad_DPad_Left) || pc->IsInputKeyDown(EKeys::Gamepad_DPad_Right);
	m_input.noteMoveKeys(glm::vec2(v.X, v.Y * -1.f), dpadMoveDown);
}

void UOGBrawlerInputCollectionComponent::onMoveStick(const FInputActionValue& Value)
{
	const FVector2D v = Value.Get<FVector2D>();
	m_input.noteLeftStick(glm::vec2(v.X, v.Y * -1.f), brawlerInputCollection::loadRoutingSettings());
}

void UOGBrawlerInputCollectionComponent::onAim(const FInputActionValue& Value)
{
	const FVector2D v = Value.Get<FVector2D>();
	m_input.noteRightStick(glm::vec2(v.X, v.Y), brawlerInputCollection::loadRoutingSettings());
}

void UOGBrawlerInputCollectionComponent::onLook(const FInputActionValue& Value)
{
	const FVector2D v = Value.Get<FVector2D>();
	m_lookStick += glm::vec2(v.X, v.Y);
}

void UOGBrawlerInputCollectionComponent::onBlockLook(const FInputActionValue& /*Value*/)
{
	m_input.toggleBlockLook();
}

void UOGBrawlerInputCollectionComponent::onHoldGuard(const FInputActionValue& Value)
{
	m_input.setHoldGuard(Value.Get<bool>());
}

namespace
{
	void setMovementSchemeFromTable(const dInput::ActionDescriptor& action)
	{
		const dInput::controlModeTexts::ControlModeEntry* entry = dInput::controlModeTexts::findControlModeEntry(&action);
		if (ensure(entry != nullptr && entry->kind == dInput::controlModeTexts::ControlModeKind::MovementScheme))
			dAttackMachineSimulation::g_movementScheme = entry->scheme;
	}
} // namespace

void UOGBrawlerInputCollectionComponent::onSetSchemeCameraRelative(const FInputActionValue& /*Value*/)
{
	setMovementSchemeFromTable(dInput::gameMapping::SetSchemeCameraRelative);
}

void UOGBrawlerInputCollectionComponent::onSetSchemeAimRelative(const FInputActionValue& /*Value*/)
{
	setMovementSchemeFromTable(dInput::gameMapping::SetSchemeAimRelative);
}

void UOGBrawlerInputCollectionComponent::onSetSchemeMoveRelativeAim(const FInputActionValue& /*Value*/)
{
	setMovementSchemeFromTable(dInput::gameMapping::SetSchemeMoveRelativeAim);
}

void UOGBrawlerInputCollectionComponent::onSetSchemeAimRelativeSwapped(const FInputActionValue& /*Value*/)
{
	setMovementSchemeFromTable(dInput::gameMapping::SetSchemeAimRelativeSwapped);
}

void UOGBrawlerInputCollectionComponent::onToggleControlsLegend(const FInputActionValue& /*Value*/)
{
	controlsHudUImpl::toggleLegend();
}

void UOGBrawlerInputCollectionComponent::onLeftAttack(const FInputActionValue& Value)
{
	m_input.setLeftAttack(Value.Get<bool>());
}

void UOGBrawlerInputCollectionComponent::onRightAttack(const FInputActionValue& Value)
{
	m_input.setRightAttack(Value.Get<bool>());
}

simulatableBrawler::PlayerInput UOGBrawlerInputCollectionComponent::buildPlayerInput(
    const SimulationTimeStep& step, uint32 componentId,
    const LocalInputCache<simulatableBrawler::PlayerInput>& localInputCache)
{
	const brawlerInputCollection::BrawlerInputSample* const sample = m_input.acquireLatestSample();
#if OG_LATENCY_BUDGET_DIAGNOSTICS
	m_consumedSampledSeconds.store(sample != nullptr ? sample->sampledSeconds : 0.0, std::memory_order_relaxed);
#endif
	const simulatableBrawler::PlayerInput packed = brawlerInputCollection::buildPlayerInput(
		sample, step.getTick(), localInputCache, brawlerInputCollection::loadRoutingSettings());
	if (!brawlerInputCollection::feedsSimulation(sample))
		return packed;
	checkUnitAim(packed.aimDirection);

	OG_LOG_ROUTED(LogOGSimTick,
		TEXT("[ClientPrediction] id=%u tick=%u attackLeft=%d triggeredActionId=%u movementFlags=0x%02X"),
		componentId, step.getTick(), packed.attackLeft ? 1 : 0, packed.triggeredActionId,
		static_cast<uint32>(packed.flags));

	return packed;
}

simulatableBrawler::PlayerInput UOGBrawlerInputCollectionComponent::buildLatestVisualizationInput() const
{
	const simulatableBrawler::PlayerInput live = brawlerInputCollection::buildLatestVisualizationInput(
		m_input.liveSample(), brawlerInputCollection::loadRoutingSettings());
	if (hasInputComponent())
		checkUnitAim(live.aimDirection);
	return live;
}
