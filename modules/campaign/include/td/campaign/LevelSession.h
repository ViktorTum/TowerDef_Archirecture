#pragma once
#include <memory>
#include <string>
#include <vector>

#include "td/engine/SimulationEngine.h"

namespace td::campaign {

struct LoggedCommand {
    std::int64_t tick;
    std::shared_ptr<const td::commands::Command> command;
};

class LevelSession {
public:
    LevelSession(std::string nodeId, std::shared_ptr<td::engine::SimulationEngine> engine);

    const std::string& nodeId() const { return nodeId_; }

    void advance(td::core::Scalar deltaSeconds);
    static constexpr int kMaxStepsPerAdvance = 200;

    void submit(std::shared_ptr<const td::commands::Command> command);

    const td::state::GameState& getState() const { return engine_->getState(); }
    const td::engine::SimulationEngine& engine() const { return *engine_; }
    bool isFinished() const { return engine_->isFinished(); }
    std::string getResult() const;

    const std::vector<LoggedCommand>& commandLog() const { return log_; }

    std::vector<td::core::Diagnostic> takeRejections();

private:
    std::string nodeId_;
    std::shared_ptr<td::engine::SimulationEngine> engine_;
    td::core::Scalar leftover_ = 0;
    std::vector<LoggedCommand> log_;
    std::vector<td::core::Diagnostic> rejections_;
};

}
