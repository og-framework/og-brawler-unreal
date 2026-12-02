// SPDX-License-Identifier: BUSL-1.1
// docs/OGBrawlerInputCollectionComponent-rationale.md · docs/OGBrawlerInputCollectionComponent-guards.md

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "OGSimulationUnreal/InputMappingUETranslator.h"
#include "OGBrawler/InputMapping/BrawlerInputCollection.h"
#include "OGBrawler/SimulatableBrawlerTypes.h"
#include "OGSimulation/SimulationTimeContext.h"
#include "OGSimulation/Network/LocalInputCache.h"
#include "OGSimulationUnreal/UELatencyBudgetDiagnostics.h"
#include "glm/vec2.hpp"
#include "glm/vec3.hpp"

#include <atomic>

#include "OGBrawlerInputCollectionComponent.generated.h"

class UEnhancedInputComponent;
class AOGBrawlerUECharacter;
struct FInputActionValue;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class UOGBrawlerInputCollectionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UOGBrawlerInputCollectionComponent();

	void initializeTranslator();

	void addInputMappingContextForController(AController* InController);

	const InputMappingUETranslator& getTranslator() const { return m_inputTranslator; }

	void setupBindings(UEnhancedInputComponent* ic);

	void updateGameThreadCache();

	void publishSample();

#if OG_LATENCY_BUDGET_DIAGNOSTICS
	class Diagnostics
	{
	public:
		explicit Diagnostics(const UOGBrawlerInputCollectionComponent& component) : m_component(component) {}
		double inputSampledSeconds() const { return m_component.m_consumedSampledSeconds.load(std::memory_order_relaxed); }

	private:
		const UOGBrawlerInputCollectionComponent& m_component;
	};
	Diagnostics getDiagnostics() const { return Diagnostics(*this); }
#endif

	glm::vec3 buildAimDirection() const;
	glm::vec3 buildMoveDirectionWorld() const;
	static glm::vec3 getInputDirectionInCameraSpace(const glm::vec3& camForward, const glm::vec3& inputDirection);

	simulatableBrawler::PlayerInput buildPlayerInput(
		const SimulationTimeStep& step,
		uint32 componentId,
		const LocalInputCache<simulatableBrawler::PlayerInput>& localInputCache);

	simulatableBrawler::PlayerInput buildLatestVisualizationInput() const;

	glm::vec2 getMoveStick() const;
	glm::vec2 getAimStick() const;
	glm::vec2 consumeLookStick() { const glm::vec2 v = m_lookStick; m_lookStick = glm::vec2(0.f, 0.f); return v; }
	bool getLeftAttack() const { return m_input.liveSample().leftAttack; }
	bool getRightAttack() const { return m_input.liveSample().rightAttack; }
	bool getBlockLook() const { return m_input.liveSample().blockLook; }
	bool getHoldGuard() const { return m_input.liveSample().holdGuard; }
	bool hasInputComponent() const { return m_input.liveSample().hasInputComponent; }

private:
	InputMappingUETranslator m_inputTranslator;

	brawlerInputCollection::BrawlerInputCollection m_input;

#if OG_LATENCY_BUDGET_DIAGNOSTICS
	std::atomic<double> m_consumedSampledSeconds{ 0.0 };
#endif

	static double inputSampledStamp()
	{
#if OG_LATENCY_BUDGET_DIAGNOSTICS
		return FPlatformTime::Seconds();
#else
		return 0.0;
#endif
	}

	void refreshGameThreadCaches(AOGBrawlerUECharacter& ch);

	glm::vec2 m_lookStick = glm::vec2(0.f, 0.f);

	void onMove(const FInputActionValue& Value);
	void onMoveStick(const FInputActionValue& Value);
	void onAim(const FInputActionValue& Value);
	void onLook(const FInputActionValue& Value);
	void onBlockLook(const FInputActionValue& Value);
	void onHoldGuard(const FInputActionValue& Value);
	void onLeftAttack(const FInputActionValue& Value);
	void onRightAttack(const FInputActionValue& Value);
	void onSetSchemeCameraRelative(const FInputActionValue& Value);
	void onSetSchemeAimRelative(const FInputActionValue& Value);
	void onSetSchemeMoveRelativeAim(const FInputActionValue& Value);
	void onSetSchemeAimRelativeSwapped(const FInputActionValue& Value);
	void onToggleControlsLegend(const FInputActionValue& Value);
};
