#pragma once
#include <memory>
#include <string>
#include <vector>

#include "td/api/Dto.h"

namespace td::api {

class GameSession {
public:
    GameSession();
    ~GameSession();
    GameSession(const GameSession&) = delete;
    GameSession& operator=(const GameSession&) = delete;

    std::vector<std::string> loadLevel(const LevelConfig& level);

    LevelInfo levelInfo() const;

    void tick();
    Snapshot snapshot() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace td::api
