#include "td/api/GameSession.h"

#include <algorithm>
#include <cmath>
#include <set>

#include "td/core/FixedTimeStep.h"
#include "td/core/HexCoord.h"

namespace td::api {

namespace {

using td::core::HexCoord;

constexpr double kStepSeconds = 0.05;

bool positive(double v) { return std::isfinite(v) && v > 0; }

bool validId(const std::string& id) {
    if (id.empty()) return false;
    return std::all_of(id.begin(), id.end(), [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_';
    });
}

std::set<HexCoord> mapCells(int width, int height) {
    std::set<HexCoord> cells;
    for (int r = 0; r < height; ++r) {
        const int qStart = -(r / 2);
        for (int q = qStart; q < qStart + width; ++q) cells.insert(HexCoord(q, r));
    }
    return cells;
}

std::vector<std::string> validate(const LevelConfig& c) {
    std::vector<std::string> out;
    auto bad = [&](std::string m) { out.push_back(std::move(m)); };

    if (c.width < 3 || c.width > 32 || c.height < 3 || c.height > 32)
        bad("map: width and height must be 3..32");

    if (c.road.size() < 2) bad("road: needs at least 2 cells (spawn and goal)");
    if (c.width >= 3 && c.height >= 3) {
        const std::set<HexCoord> cells = mapCells(c.width, c.height);
        std::set<HexCoord> seen;
        for (std::size_t i = 0; i < c.road.size(); ++i) {
            const HexCoord h(c.road[i].q, c.road[i].r);
            const std::string at = "road[" + std::to_string(i) + "]: ";
            if (cells.count(h) == 0) bad(at + "outside the map");
            if (!seen.insert(h).second) bad(at + "cell used twice");
            if (i > 0 && h.distanceTo(HexCoord(c.road[i - 1].q, c.road[i - 1].r)) != 1)
                bad(at + "not adjacent to the previous cell");
        }
    }

    if (c.startCoins < 0) bad("economy.startCoins: must not be negative");
    if (c.goalHealth < 1) bad("economy.goalHealth: must be at least 1");

    if (c.structures.empty()) bad("structures: at least one is required");
    std::set<std::string> structureIds;
    for (const StructureDef& s : c.structures) {
        const std::string at = "structures." + s.id + ": ";
        if (!validId(s.id)) bad("structures: invalid id '" + s.id + "' (use a-z, 0-9, _)");
        if (!structureIds.insert(s.id).second) bad(at + "duplicate id");
        if (s.cost < 1) bad(at + "cost must be at least 1");
        if (!positive(s.range)) bad(at + "range must be greater than 0");
        if (!positive(s.damage)) bad(at + "damage must be greater than 0");
        if (!(std::isfinite(s.interval) && s.interval >= kStepSeconds - 1e-9))
            bad(at + "interval must be at least one tick (0.05 s)");
    }

    if (c.enemies.empty()) bad("enemies: at least one is required");
    std::set<std::string> enemyIds;
    for (const EnemyDef& e : c.enemies) {
        const std::string at = "enemies." + e.id + ": ";
        if (!validId(e.id)) bad("enemies: invalid id '" + e.id + "' (use a-z, 0-9, _)");
        if (!enemyIds.insert(e.id).second) bad(at + "duplicate id");
        if (!positive(e.health)) bad(at + "health must be greater than 0");
        if (!positive(e.speed)) bad(at + "speed must be greater than 0");
        if (e.reward < 0) bad(at + "reward must not be negative");
    }

    if (c.waves.empty()) bad("waves: at least one is required");
    for (std::size_t i = 0; i < c.waves.size(); ++i) {
        const WaveDef& w = c.waves[i];
        const std::string at = "waves[" + std::to_string(i) + "]: ";
        if (enemyIds.count(w.enemy) == 0) bad(at + "unknown enemy '" + w.enemy + "'");
        if (w.count < 1) bad(at + "count must be at least 1");
        if (!(std::isfinite(w.interval) && w.interval >= kStepSeconds - 1e-9))
            bad(at + "interval must be at least one tick (0.05 s)");
    }
    return out;
}

}  // namespace

struct GameSession::Impl {
    LevelInfo info;
    long long tick = 0;
};

GameSession::GameSession() : impl_(std::make_unique<Impl>()) {}
GameSession::~GameSession() = default;

std::vector<std::string> GameSession::loadLevel(const LevelConfig& level) {
    std::vector<std::string> problems = validate(level);
    if (!problems.empty()) return problems;

    auto fresh = std::make_unique<Impl>();
    fresh->info.name = level.name;
    fresh->info.cells = static_cast<int>(mapCells(level.width, level.height).size());
    fresh->info.roadLength = static_cast<int>(level.road.size());
    fresh->info.structures = static_cast<int>(level.structures.size());
    fresh->info.enemies = static_cast<int>(level.enemies.size());
    fresh->info.waves = static_cast<int>(level.waves.size());
    impl_ = std::move(fresh);
    return {};
}

LevelInfo GameSession::levelInfo() const { return impl_->info; }

void GameSession::tick() { ++impl_->tick; }

Snapshot GameSession::snapshot() const { return Snapshot{impl_->tick}; }

}  // namespace td::api
