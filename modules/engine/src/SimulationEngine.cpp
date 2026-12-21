#include "td/engine/SimulationEngine.h"

#include "td/commands/Placement.h"
#include "td/engine/Phases.h"

namespace td::engine {

SimulationEngine::SimulationEngine(std::shared_ptr<const EngineConfig> config)
    : config_(config),
      state_(config->level().id, config->level().startCoins, config->level().lives,
             config->level().waves.size()) {
    for (const auto& item : config_->level().placed) {
        const auto* type = config_->project().structures().find(item.structureId);
        if (type != nullptr) td::commands::placeStructure(state_, config_->route(), *type, item.cell);
    }
    phases_.push_back(std::make_unique<WaveSpawnPhase>(config_));
    phases_.push_back(std::make_unique<SpawnerPhase>(config_));
    phases_.push_back(std::make_unique<MovementPhase>(config_));
    phases_.push_back(std::make_unique<TowerPhase>(config_));
    phases_.push_back(std::make_unique<DodgePhase>(config_));
    phases_.push_back(std::make_unique<ProjectilePhase>(config_));
    phases_.push_back(std::make_unique<CombatPhase>(config_));
    phases_.push_back(std::make_unique<DeathPhase>(config_));
    phases_.push_back(std::make_unique<EndConditionPhase>(config_));
}

td::core::Result<std::shared_ptr<SimulationEngine>> SimulationEngine::create(
    const td::defs::GameProject& project, const td::defs::LevelId& levelId,
    const td::mechanics::MechanicRegistry& mechanics, td::core::Scalar dtSeconds) {
    const auto config = EngineConfig::create(project, levelId, mechanics, dtSeconds);
    if (!config.isOk()) return td::core::Result<std::shared_ptr<SimulationEngine>>::failure(config.error());
    return td::core::Result<std::shared_ptr<SimulationEngine>>::success(
        std::shared_ptr<SimulationEngine>(new SimulationEngine(config.value())));
}

void SimulationEngine::submit(std::shared_ptr<const td::commands::Command> command) {
    commands_.submit(std::move(command));
}

void SimulationEngine::step() {
    if (isFinished()) return;
    lastRejections_ = commands_.processTick(state_, config_->project());
    for (auto& phase : phases_) {
        phase->execute(state_);
        if (isFinished()) break;
    }
    state_.advanceTick();
}
}
