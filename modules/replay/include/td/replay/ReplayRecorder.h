#pragma once
#include "td/campaign/LevelSession.h"
#include "td/replay/ReplayRecord.h"

namespace td::replay {

class ReplayRecorder {
public:
    ReplayRecorder(td::defs::LevelId levelId, int seed = 0) : levelId_(std::move(levelId)), seed_(seed) {}

    void onCommand(std::int64_t tick, std::shared_ptr<const td::commands::Command> command);

    ReplayRecord finish(std::int64_t finalTick, std::uint64_t finalHash, const std::string& outcome) const;

    static ReplayRecord fromSession(const td::campaign::LevelSession& session, int seed = 0);

private:
    td::defs::LevelId levelId_;
    int seed_;
    std::map<std::int64_t, std::vector<std::shared_ptr<const td::commands::Command>>> commands_;
};

}
