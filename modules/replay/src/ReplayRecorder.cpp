#include "td/replay/ReplayRecorder.h"

namespace td::replay {

void ReplayRecorder::onCommand(std::int64_t tick, std::shared_ptr<const td::commands::Command> command) {
    if (command) commands_[tick].push_back(std::move(command));
}

ReplayRecord ReplayRecorder::finish(std::int64_t finalTick, std::uint64_t finalHash,
                                    const std::string& outcome) const {
    return ReplayRecord(levelId_, seed_, commands_, finalTick, finalHash, outcome);
}

ReplayRecord ReplayRecorder::fromSession(const td::campaign::LevelSession& session, int seed) {
    ReplayRecorder recorder(session.getState().levelId(), seed);
    for (const auto& logged : session.commandLog()) recorder.onCommand(logged.tick, logged.command);
    return recorder.finish(session.getState().getTick().value(), session.getState().hash(),
                           session.getResult());
}

}
