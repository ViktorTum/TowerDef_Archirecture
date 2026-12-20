#pragma once
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "td/commands/Command.h"
#include "td/defs/Ids.h"

namespace td::replay {

class ReplayRecord {
public:
    ReplayRecord(td::defs::LevelId levelId, int seed,
                 std::map<std::int64_t, std::vector<std::shared_ptr<const td::commands::Command>>> commands,
                 std::int64_t finalTick, std::uint64_t finalHash, std::string outcome)
        : levelId_(std::move(levelId)),
          seed_(seed),
          commands_(std::move(commands)),
          finalTick_(finalTick),
          finalHash_(finalHash),
          outcome_(std::move(outcome)) {}

    const td::defs::LevelId& levelId() const { return levelId_; }
    int seed() const { return seed_; }
    std::int64_t finalTick() const { return finalTick_; }
    std::uint64_t finalHash() const { return finalHash_; }
    const std::string& outcome() const { return outcome_; }

    std::vector<std::shared_ptr<const td::commands::Command>> commandsAt(std::int64_t tick) const;
    std::size_t commandCount() const;

private:
    td::defs::LevelId levelId_;
    int seed_;
    std::map<std::int64_t, std::vector<std::shared_ptr<const td::commands::Command>>> commands_;
    std::int64_t finalTick_;
    std::uint64_t finalHash_;
    std::string outcome_;
};

}
