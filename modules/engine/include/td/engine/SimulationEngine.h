#pragma once
#include <memory>
#include <vector>

#include "td/commands/CommandProcessor.h"
#include "td/core/DiagnosticList.h"
#include "td/engine/EngineConfig.h"
#include "td/engine/ISimulationPhase.h"
#include "td/state/GameState.h"

namespace td::engine {

// Runs one level. step() advances the game by one fixed time step: first the
// waiting commands are applied, then the phases run in a fixed order. With the
// same project, the same level and the same commands sent on the same ticks,
// the game always goes exactly the same way (there is no randomness and no
// real-world clock inside), which is what makes replays possible.
class SimulationEngine {
public:
    // Fails when the project is invalid or cannot run (see EngineConfig::create).
    static td::core::Result<std::shared_ptr<SimulationEngine>> create(
        const td::defs::GameProject& project, const td::defs::LevelId& levelId,
        const td::mechanics::MechanicRegistry& mechanics, td::core::Scalar dtSeconds = 0.05);

    // The command is executed at the start of the next step.
    void submit(std::shared_ptr<const td::commands::Command> command);

    // Does nothing once the level is won or lost.
    void step();

    const td::state::GameState& getState() const { return state_; }
    bool isFinished() const { return state_.outcome() != td::state::Outcome::Running; }

    // Problems of the commands of the last step (for example "not enough coins").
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

}  // namespace td::engine
