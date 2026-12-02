// SPDX-License-Identifier: BUSL-1.1
// docs/OGBrawlerSimulatableComponent-rationale.md · docs/OGBrawlerSimulatableComponent-guards.md

#include "OGBrawlerSimulatableComponent.h"
#include "OGSimulation/CompilerControl.h"
#include "OGBrawler/DAttackRadialSequence.h"
#include "OGBrawler/SimulatableBrawlerTypes.h"
#include "OGBrawler/DAttackRadialVisualization.h"
#include "OGBrawler/BrawlerProjectileVisualization.h"
#include "OGBrawler/BrawlerMovementVisualization.h"
#include "OGBrawler/DAttackAimVisualization.h"
#include "OGBrawler/DAttackVisualizationUtils.h"
#include "OGBrawler/BrawlerMovementSimulation.h"
#include "OGBrawler/BrawlerVisualizationInputSource.h"
#include "OGSimulation/DMathUtil.h"
#include "OGBrawler/DAttackMachineSimulationRuntimeTweakables.h"

#include "Logging/LogMacros.h"


#include "Math/Vector.h"
#include "Runtime/Core/Public/Templates/SharedPointer.h"
#include "Runtime/Engine/Public/Physics/PhysicsFiltering.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"

#include "OGBrawlerUnreal/DAttackCircleUImplementation.h"
#include "OGBrawlerUnreal/DShapeUImplementation.h"
#include "OGBrawlerUnreal/OGBrawlerInputCollectionComponent.h"
#include "OGBrawlerUnreal/OGBrawlerUECharacter.h"
#include "OGBrawlerUnreal/DAttackCircularVisualizationUimpl.h"
#include "OGSimulationUnreal/LoggingFunctorUImpl.h"
#include "OGSimulation/SimulationTimeContext.h"
#include "OGBrawlerUnreal/OGBrawlerSimulationManager.h"
#include "OGBrawlerUnreal/InputHistoryVisualizationUImpl.h"
#include "OGBrawlerUnreal/PresentationRecorderUImpl.h"
#include "OGSimulation/SimulationFrame.h"

#include "glm/ext/matrix_transform.hpp"
#include "glm/mat4x4.hpp"
#include <stdexcept>
#include <variant>

#include "Net/UnrealNetwork.h"
#include "Engine/Engine.h"



OGSIM_OPTIMIZE_OFF

namespace DAttackFakeInputCVars
{
	bool rightAttackInput = false;
	static FAutoConsoleVariableRef CRightAttackInput(
		TEXT("DAttackFakeInput.RightAttack"),
		rightAttackInput,
		TEXT("test\n")
		TEXT("test)"),
		ECVF_Default);

	bool leftAttackInput = false;
	static FAutoConsoleVariableRef CLeftAttackInputCVar(
		TEXT("DAttackFakeInput.LightAttack"),
		leftAttackInput,
		TEXT("test\n")
		TEXT("test)"),
		ECVF_Default);	
	
}
namespace DAttackRadialSimulationCVars
{
	int attackSegments = 16;
	static FAutoConsoleVariableRef attackSegmentsCVar(
		TEXT("DAttackRadialSimulation.attackSegments"),
		attackSegments,
		TEXT("test)"),
		ECVF_Default);	
	
	float innerRadius = 90.f;
	static FAutoConsoleVariableRef innerRadiusCVar(
		TEXT("DAttackRadialSimulation.innerRadius"),
		innerRadius,
		TEXT("test)"),
		ECVF_Default);	
	
	float outerRadius = 300.f;
	static FAutoConsoleVariableRef outerRadiusCVar(
		TEXT("DAttackRadialSimulation.outerRadius"),
		outerRadius,
		TEXT("test)"),
		ECVF_Default);

	float thickness = 70.f;
	static FAutoConsoleVariableRef thicknessCVar(
		TEXT("DAttackRadialSimulation.thickness"),
		thickness,
		TEXT("test)"),
		ECVF_Default);

	bool offsetWithSegmentHalf = true;
	static FAutoConsoleVariableRef offsetWithSegmentHalfCVar(
		TEXT("DAttackRadialSimulation.offsetWithSegmentHalf"),
		offsetWithSegmentHalf,
		TEXT("test)"),
		ECVF_Default);

	float forwardRangeMultiplier = 1.f;
	static FAutoConsoleVariableRef forwardRangeMultiplierCVar(
		TEXT("DAttackRadialSimulation.forwardRangeMultiplier"),
		forwardRangeMultiplier,
		TEXT("test)"),
		ECVF_Default);
}

namespace DAttackRadialVisualizationCVars
{
	bool loggingEnabled = false;
	static FAutoConsoleVariableRef loggingEnabledCVar(
		TEXT("DAttackRadialVisualization.loggingEnabled"),
		loggingEnabled,
		TEXT("test)"),
		ECVF_Default);
}

namespace OGBrawlerMovementVisualizationCVars
{
	bool movementVizEnabled = false;
	static FAutoConsoleVariableRef movementVizEnabledCVar(
		TEXT("OGBrawler.Viz.Movement"),
		movementVizEnabled,
		TEXT("Draw the movement sub-simulation's debug readout for every simulated character: the "
			"capsule outline at the SIM's position (coloured by SupportState, red while frozen), the "
			"sim velocity, the surface normal and the (u, v, up) frame as four SEPARATE rays at the "
			"probe point, the ride-height / probe-reach band marks, and the signed servo error "
			"(rideHeight - clearance). Off by default; costs one bool read when off."),
		ECVF_Default);
}

namespace DAttackTargetVisualizationCVars
{
	bool legacyEnemyRangeArcsEnabled = false;
	static FAutoConsoleVariableRef legacyEnemyRangeArcsEnabledCVar(
		TEXT("DAttackTargetVisualization.legacyEnemyRangeArcsEnabled"),
		legacyEnemyRangeArcsEnabled,
		TEXT("Enable the legacy per-enemy inner-circle arc segments (outlined + solid). Off by default; enable for A/B comparison against the new block-prediction viz. Slated for removal once the new viz is confirmed as an improvement."),
		ECVF_Default);
}

#if OG_PRESENTATION_RECORDER
namespace
{
	struct RecordingRendererUImpl
	{
		DAttackRendererFunctorUImpl inner;
		const UWorld* world;
		const FTickFunction* tick;
		std::uint32_t owner;

		void record(vizDrawList::VizOp op, std::vector<glm::vec3> points, std::vector<float> scalars,
			std::vector<std::uint32_t> words) const
		{
			presentationRecord::VizCall call;
			call.where = presentationRecorderUImpl::place(world, presentationRecorderUImpl::tickGroupOf(*tick));
			call.owner = owner;
			call.op = op;
			call.points = std::move(points);
			call.scalars = std::move(scalars);
			call.words = std::move(words);
			presentationRecorderUImpl::write(call);
		}

		void drawLine(glm::vec3 start, glm::vec3 end, unsigned int colorId, float thickness) const
		{
			record(vizDrawList::VizOp::Line, { start, end }, { thickness }, { colorId });
			inner.drawLine(start, end, colorId, thickness);
		}

		void drawCircleArc(glm::vec3 centerPosition, glm::vec3 direction, float radius, float angle, unsigned int colorId,
			float thickness) const
		{
			record(vizDrawList::VizOp::CircleArc, { centerPosition, direction }, { radius, angle, thickness }, { colorId });
			inner.drawCircleArc(centerPosition, direction, radius, angle, colorId, thickness);
		}

		void drawTriangle(glm::vec3 one, glm::vec3 two, glm::vec3 three, unsigned int colorId) const
		{
			record(vizDrawList::VizOp::Triangle, { one, two, three }, {}, { colorId });
			inner.drawTriangle(one, two, three, colorId);
		}

		void drawPoint(glm::vec3 point) const
		{
			record(vizDrawList::VizOp::Point, { point }, {}, {});
			inner.drawPoint(point);
		}

		void drawSphere(glm::vec3 position, float radius, unsigned int colorId, float lifetime = -1.f) const
		{
			record(vizDrawList::VizOp::Sphere, { position }, { radius, lifetime }, { colorId });
			inner.drawSphere(position, radius, colorId, lifetime);
		}

		void drawSolidBox(glm::vec3 position, const glm::mat3& rotation, glm::vec3 extents, unsigned int colorId) const
		{
			std::vector<float> columns;
			for (int column = 0; column < 3; ++column)
			{
				for (int row = 0; row < 3; ++row)
					columns.push_back(rotation[column][row]);
			}
			record(vizDrawList::VizOp::SolidBox, { position, extents }, std::move(columns), { colorId });
			inner.drawSolidBox(position, rotation, extents, colorId);
		}

		void drawMesh(const std::vector<glm::vec3>& vertices, const std::vector<unsigned int>& indicies, unsigned int colorId,
			unsigned int alpha = 150) const
		{
			std::vector<std::uint32_t> words{ colorId, alpha };
			words.insert(words.end(), indicies.begin(), indicies.end());
			record(vizDrawList::VizOp::Mesh, vertices, {}, std::move(words));
			inner.drawMesh(vertices, indicies, colorId, alpha);
		}
	};
}
#endif


UOGBrawlerSimulatableComponent::UOGBrawlerSimulatableComponent(const FObjectInitializer& ObjectInitializer)
	: UActorComponent(ObjectInitializer)
{
	m_staticData.emplace();



	PrimaryComponentTick.SetTickFunctionEnable(true);
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
	PrimaryComponentTick.TickGroup = ETickingGroup::TG_DuringPhysics;


}


void UOGBrawlerSimulatableComponent::BeginPlay()
{
	UActorComponent::BeginPlay();

	beginRegistration();

}

ueSimulatableOwnerRegistration::Initialization UOGBrawlerSimulatableComponent::initializeWithManager(
	AOGBrawlerSimulationManager& manager, AActor& owner)
{
	if (AOGBrawlerUECharacter* brawlerOwner = Cast<AOGBrawlerUECharacter>(&owner))
		m_ownerInputCollection = brawlerOwner->getInputCollection();

	if (!manager.session().hasGameThreadVizWorld())
		return ueSimulatableOwnerRegistration::Initialization::Ready;

	{
		QueryVolumeDescriptor targetVisDescriptor{
			SphereGeometry{m_staticData->m_attackCircle.getOuterRadius() * 2.f},
			collisionCategory::bodyAndGuard,
			glm::mat4(1.f),
			collisionCategory::queryRouting};

		const std::optional<QueryVolumeId> targetVolume = manager.session().registerVizVolume(targetVisDescriptor, owner);
		if (!targetVolume.has_value())
			return ueSimulatableOwnerRegistration::Initialization::Retry;
		m_targetVisualizationVolumeIds.push_back(*targetVolume);
	}
	m_vizStates.target.emplace(m_targetVisualizationVolumeIds);
	m_vizStates.aim.emplace();
	m_vizStates.blockPrediction.emplace(m_targetVisualizationVolumeIds);

	return ueSimulatableOwnerRegistration::Initialization::Ready;
}

SimCharacterId UOGBrawlerSimulatableComponent::simCharacterId() const
{
	const AOGBrawlerUECharacter* character = Cast<AOGBrawlerUECharacter>(GetOwner());
	return (character != nullptr) ? character->GetSimCharacterId() : SimCharacterId::None;
}

ueSimulatableOwnerRegistration::ResolvedKey UOGBrawlerSimulatableComponent::resolveRegistrationKey(
	AOGBrawlerSimulationManager& manager, bool isAuthority)
{
	AOGBrawlerUECharacter* character = Cast<AOGBrawlerUECharacter>(GetOwner());
	checkf(character != nullptr,
		TEXT("UOGBrawlerSimulatableComponent must be attached to an AOGBrawlerUECharacter: the pawn carries ")
		TEXT("the replicated SimCharacterId this component registers under"));

	if (isAuthority && character->GetSimCharacterId() == SimCharacterId::None)
	{
		const SimCharacterId assigned = manager.roster().allocateSimCharacterId(manager.GetNetMode());
		// ⛔G-01  docs/OGBrawlerSimulatableComponent-guards.md
		if (assigned == SimCharacterId::None)
			return ueSimulatableOwnerRegistration::ResolvedKey::abandon();
		character->SetAuthoritativeSimCharacterId(assigned);
	}

	const SimCharacterId simId = character->GetSimCharacterId();
	if (simId == SimCharacterId::None)
		return ueSimulatableOwnerRegistration::ResolvedKey::retry();

	if (!isAuthority)
	{
		// ⛔G-39  docs/OGBrawlerSimulatableComponent-guards.md
		switch (manager.session().clientBindStep(toStorageKey(simId), character->GetLocalRole() == ROLE_AutonomousProxy))
		{
		case ClientBindStep::Wait:
			return ueSimulatableOwnerRegistration::ResolvedKey::retry();
		case ClientBindStep::Abandon:
			return ueSimulatableOwnerRegistration::ResolvedKey::abandon();
		case ClientBindStep::Ready:
			break;
		}
	}

	return ueSimulatableOwnerRegistration::ResolvedKey::ready(toStorageKey(simId));
}

UELatencyBudgetDiagnostics<BrawlerSessionTraitsUImpl>::InputProvider UOGBrawlerSimulatableComponent::makeInputProvider(unsigned int key)
{
	UOGBrawlerInputCollectionComponent* ic = m_ownerInputCollection;
	const uint32 id = key;
	// ⛔G-05  docs/OGBrawlerSimulatableComponent-guards.md
	return [ic, id](const SimulationTimeStep& step,
	                const LocalInputCache<simulatableBrawler::PlayerInput>& localInputCache) {
		return ic->buildPlayerInput(step, id, localInputCache);
	};
}

SimulatableBrawler UOGBrawlerSimulatableComponent::makeSimulatable()
{
	return SimulatableBrawler(*m_staticData);
}

void UOGBrawlerSimulatableComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	const bool isAuthority = (GetNetMode() != NM_Client);
	AOGBrawlerSimulationManager* manager = AOGBrawlerSimulationManager::instanceFor(GetWorld(), isAuthority);
	if (manager != nullptr)
		manager->unregisterFromNewFramework(simCharacterId(), *this, isAuthority);

	UActorComponent::EndPlay(EndPlayReason);
}


unsigned int UOGBrawlerSimulatableComponent::storageKeyOfOwner() const
{
	return toStorageKey(simCharacterId());
}

template class UESimulatableOwnerBinding<UOGBrawlerSimulatableComponent, BrawlerSessionTraitsUImpl>;

void UOGBrawlerSimulatableComponent::TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	UActorComponent::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const bool vizIsAuthority = (GetNetMode() != NM_Client);
	AOGBrawlerSimulationManager* vizManager = AOGBrawlerSimulationManager::instanceFor(GetWorld(), vizIsAuthority);
	if (vizManager == nullptr)
		return;

	const unsigned int ownKey = toStorageKey(simCharacterId());
	// ⛔G-26  docs/OGBrawlerSimulatableComponent-guards.md
	const brawlerPresentation::PresentationOptions vizOptions{OGBrawlerMovementVisualizationCVars::movementVizEnabled,
		DAttackTargetVisualizationCVars::legacyEnemyRangeArcsEnabled, brawlerPresentation::kDefaultFacingRule};
#if OG_PRESENTATION_RECORDER
	const auto visualizeRecorded = [&]()
	{
		presentationRecord::VizBegin begin;
		begin.where = presentationRecorderUImpl::place(GetWorld(), presentationRecorderUImpl::tickGroupOf(PrimaryComponentTick));
		begin.owner = ownKey;
		begin.deltaSeconds = DeltaTime;
		presentationRecorderUImpl::write(begin);
		const brawlerPresentation::VisualizedFrame frame = brawlerPresentation::visualizeBrawler(vizManager->session(), ownKey,
			m_ownerInputCollection, *m_staticData, m_vizStates,
			RecordingRendererUImpl{ DAttackRendererFunctorUImpl(GetWorld()), GetWorld(), &PrimaryComponentTick, ownKey },
			LoggingFunctorUImpl(DAttackRadialVisualizationCVars::loggingEnabled), vizOptions, DeltaTime);
		presentationRecord::VizEnd end;
		end.where = presentationRecorderUImpl::place(GetWorld(), presentationRecorderUImpl::tickGroupOf(PrimaryComponentTick));
		end.owner = ownKey;
		end.drew = frame.state != nullptr;
		presentationRecorderUImpl::write(end);
		return frame;
	};
#endif
	const brawlerPresentation::VisualizedFrame visualized =
#if OG_PRESENTATION_RECORDER
		presentationRecorderUImpl::active() ? visualizeRecorded() :
#endif
		brawlerPresentation::visualizeBrawler(vizManager->session(), ownKey,
		m_ownerInputCollection, *m_staticData, m_vizStates, DAttackRendererFunctorUImpl(GetWorld()),
		LoggingFunctorUImpl(DAttackRadialVisualizationCVars::loggingEnabled), vizOptions, DeltaTime);
	if (visualized.state == nullptr)
		return;

	{
		const simulatableBrawler::State* attackSimState = &(visualized.state->getState());
		const std::optional<simulatableBrawler::PlayerInput>& vizPlayerInput = visualized.vizPlayerInput;

		// ⛔G-27  docs/OGBrawlerSimulatableComponent-guards.md
		if (!inputHistoryVisualizationUImpl::masterEnabled())
			return;

		{
			const bool feedRowPanel   = inputHistoryVisualizationUImpl::displayEnabled();
			const bool feedAnyBar     = inputHistoryVisualizationUImpl::anyBarEnabled();
			const bool feedInputDelay = inputHistoryVisualizationUImpl::inputDelayEnabled();

			// ⛔G-28  docs/OGBrawlerSimulatableComponent-guards.md
			if (!feedRowPanel && !feedAnyBar)
				return;

			const unsigned int ownCharacterId = ownKey;

			if (feedRowPanel)
			{
				const std::optional<unsigned int> rowCharacterId =
					inputHistoryVisualizationUImpl::firstLocalCharacterId(GetWorld());

				// ⛔G-29  docs/OGBrawlerSimulatableComponent-guards.md
				if (rowCharacterId.has_value() && *rowCharacterId == ownCharacterId)
				{
					vizManager->inputHistoryFeed().pollInputHistory(*rowCharacterId,
						visualized.predictionTick,
						dAttackMachineSimulation::g_moveStickDeadzone.load());
				}
			}

			if (feedAnyBar)
			{
				std::optional<brawlerInputHistoryVisualization::CaptureRowFields> liveInput;
				if (vizPlayerInput.has_value())
				{
					// ⛔G-31  docs/OGBrawlerSimulatableComponent-guards.md
					liveInput = brawlerInputHistoryVisualization::captureRowFieldsOf(
						*vizPlayerInput,
						dAttackMachineSimulation::g_moveStickDeadzone.load());
				}

				// ⛔G-30  docs/OGBrawlerSimulatableComponent-guards.md
				vizManager->inputHistoryFeed().pollInputHistoryLanes(ownCharacterId,
					visualized.predictionTick,
					(*attackSimState).get<dAttackMachineSimulation::State>().m_currentState,
					liveInput,
					inputHistoryVisualizationUImpl::pauseLanesWhileIdle(),
					feedInputDelay);
			}
		}
	}




}

std::optional<BrawlerVizGround> UOGBrawlerSimulatableComponent::vizGround() const
{
	const AOGBrawlerSimulationManager* vizManager = AOGBrawlerSimulationManager::instanceFor(GetWorld(), GetNetMode() != NM_Client);
	if (vizManager == nullptr)
		return std::nullopt;
	const unsigned int ownKey = toStorageKey(simCharacterId());
	const std::optional<dAttackGuardSimulation::State> guard =
		vizManager->session().getVizSlice<dAttackGuardSimulation::State>(ownKey);
	const std::optional<brawlerMovementSimulation::State> movement =
		vizManager->session().getVizSlice<brawlerMovementSimulation::State>(ownKey);
	if (!guard.has_value() || !movement.has_value())
		return std::nullopt;
	const uint8_t supportBits = static_cast<uint8_t>(
		(movement->flags & brawlerMovementSimulation::kFlagSupportMask) >> brawlerMovementSimulation::kFlagSupportShift);
	return BrawlerVizGround{ dAttackVisualizationUtils::guardBodyUp(*guard),
		supportBits != static_cast<uint8_t>(brawlerMovementSimulation::SupportState::Unsupported) };
}

// ⛔G-35  docs/OGBrawlerSimulatableComponent-guards.md
OGSIM_OPTIMIZE_ON

