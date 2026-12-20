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

    std::string build(const std::string& structureId, int q, int r);

    void update(double deltaSeconds);

    void tick();

    Snapshot snapshot() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
