#pragma once
#include <memory>
#include <vector>

#include "td/commands/CommandProcessor.h"
#include "td/core/DiagnosticList.h"
#include "td/engine/EngineConfig.h"
#include "td/engine/ISimulationPhase.h"
#include "td/state/GameState.h"

namespace td::engine {

class SimulationEngine {
public:

    static td::core::Result<std::shared_ptr<SimulationEngine>> create(
        const td::defs::GameProject& project, const td::defs::LevelId& levelId,
        const td::mechanics::MechanicRegistry& mechanics, td::core::Scalar dtSeconds = 0.05);

    void submit(std::shared_ptr<const td::commands::Command> command);

    void step();

    const td::state::GameState& getState() const { return state_; }
    bool isFinished() const { return state_.outcome() != td::state::Outcome::Running; }

    const td::core::DiagnosticList& lastRejections() const { return lastRejections_; }
    const EngineConfig& config() const { return *config_; }

private:
    SimulationEngine(std::shared_ptr<const EngineConfig> config);

    std::shared_ptr<const EngineConfig> config_;
    td::state::GameState state_;
    td::commands::CommandProcessor commands_;
    std::vector<std::unique_ptr<ISimulationPhase>> phases_;
    td::core::DiagnosticList lastRejections_;
};

}
