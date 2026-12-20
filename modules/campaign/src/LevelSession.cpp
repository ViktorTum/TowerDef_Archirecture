#include "td/campaign/LevelSession.h"

namespace td::campaign {

LevelSession::LevelSession(std::string nodeId, std::shared_ptr<td::engine::SimulationEngine> engine)
    : nodeId_(std::move(nodeId)), engine_(std::move(engine)) {}

void LevelSession::advance(td::core::Scalar deltaSeconds) {
    if (!(deltaSeconds > 0) || isFinished()) return;
    const td::core::Scalar step = engine_->config().step().seconds();
    leftover_ += deltaSeconds;
    int steps = 0;
    while (leftover_ + 1e-12 >= step && !isFinished()) {
        if (steps == kMaxStepsPerAdvance) {
            leftover_ = 0;
            return;
        }
        engine_->step();
        for (const auto& problem : engine_->lastRejections()) rejections_.push_back(problem);
        leftover_ -= step;
        ++steps;
    }
}

void LevelSession::submit(std::shared_ptr<const td::commands::Command> command) {
    if (!command) return;
    log_.push_back({engine_->getState().getTick().value(), command});
    engine_->submit(std::move(command));
}

std::vector<td::core::Diagnostic> LevelSession::takeRejections() {
    std::vector<td::core::Diagnostic> out;
    out.swap(rejections_);
    return out;
}

std::string LevelSession::getResult() const { return td::state::toString(getState().outcome()); }

}
