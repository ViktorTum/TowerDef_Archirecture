#include "td/replay/ReplayPlayer.h"

namespace td::replay {

td::core::Result<std::shared_ptr<ReplayPlayer>> ReplayPlayer::create(
    const ReplayRecord& record, const td::defs::GameProject& project,
    const td::mechanics::MechanicRegistry& mechanics) {
    using R = td::core::Result<std::shared_ptr<ReplayPlayer>>;
    const auto engine = td::engine::SimulationEngine::create(project, record.levelId(), mechanics);
    if (!engine.isOk()) return R::failure(engine.error());
    return R::success(std::shared_ptr<ReplayPlayer>(new ReplayPlayer(record, project, mechanics, engine.value())));
}

void ReplayPlayer::stepWith(td::engine::SimulationEngine& engine, const ReplayRecord& record) {
    for (const auto& command : record.commandsAt(engine.getState().getTick().value())) engine.submit(command);
    engine.step();
}

void ReplayPlayer::step() {
    if (isFinished()) return;
    stepWith(*engine_, record_);
}

void ReplayPlayer::seek(std::int64_t tick) {
    if (tick < getState().getTick().value()) {

        const auto fresh = td::engine::SimulationEngine::create(project_, record_.levelId(), mechanics_);
        if (!fresh.isOk()) return;
        engine_ = fresh.value();
    }
    while (getState().getTick().value() < tick && !isFinished()) stepWith(*engine_, record_);
}

bool ReplayPlayer::verify() const {
    const auto fresh = td::engine::SimulationEngine::create(project_, record_.levelId(), mechanics_);
    if (!fresh.isOk()) return false;
    const auto& engine = fresh.value();
    while (engine->getState().getTick().value() < record_.finalTick() && !engine->isFinished())
        stepWith(*engine, record_);
    return engine->getState().getTick().value() == record_.finalTick() &&
           engine->getState().hash() == record_.finalHash() &&
           td::state::toString(engine->getState().outcome()) == record_.outcome();
}

}
