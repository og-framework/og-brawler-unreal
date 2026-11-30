// SPDX-License-Identifier: BUSL-1.1
// docs/BrawlerCompositionUImpl-rationale.md · docs/BrawlerCompositionUImpl-guards.md

#pragma once

#include "OGBrawler/BrawlerComposition.h"

#include <type_traits>

using BrawlerCompositionUImpl = BrawlerComposition<EngineTraits>;

static_assert(std::is_same_v<BrawlerCompositionUImpl::Systems,
	SystemList<
		brawlerHitDetection::System<EngineTraits::BodyAdapter, EngineTraits::QueryAdapter>,
		brawlerHitRouting::System,
		brawlerRingout::ScoreSystem,
		brawlerRingout::RespawnSlotSystem>>,
	"BrawlerCompositionUImpl::Systems must be the brawler's four systems in their order before og-brawler-bevy task 1 moved "
	"the composition into og-brawler's BrawlerComposition: hit detection over the Unreal engine traits' two adapters, hit "
	"routing, the ring-out score, the ring-out respawn slot. Firing order is template order.");
static_assert(std::is_same_v<BrawlerCompositionUImpl::SystemsExec,
	SimulationSystemsExecutor<SimulatableList<SimulatableBrawler>, simulatableBrawler::StaticData,
		brawlerHitDetection::System<EngineTraits::BodyAdapter, EngineTraits::QueryAdapter>,
		brawlerHitRouting::System,
		brawlerRingout::ScoreSystem,
		brawlerRingout::RespawnSlotSystem>>,
	"BrawlerCompositionUImpl::SystemsExec must be the systems executor it was before og-brawler-bevy task 1: over the "
	"brawler's simulatables and static data, with the four systems in that order.");
static_assert(std::is_same_v<BrawlerCompositionUImpl::Manager,
	SimulationManager<
		SimulationIntegrationExecutor<simulatableBrawler::StaticData, EngineTraits::BodyAdapter, EngineTraits::QueryAdapter,
			SimulatableBrawler>,
		SimulationNetSync<SimulatableBrawler>,
		SimulationInputResolution<SimulatableBrawler>,
		SimulationReconciliation<SimulatableBrawler>,
		BrawlerCompositionUImpl::SystemsExec,
		SimulationObjectStorage<SimulatableBrawler>,
		simulatableBrawler::StaticData>>,
	"BrawlerCompositionUImpl::Manager must be the simulation manager it was before og-brawler-bevy task 1: the integration "
	"executor over the Unreal engine traits' adapters, the three peers and the storage over the brawler, the systems "
	"executor pinned above and the brawler's static data.");
