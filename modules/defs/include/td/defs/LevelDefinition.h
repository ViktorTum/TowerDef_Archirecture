#pragma once
#include <string>
#include <utility>
#include <vector>

#include "td/core/HexCoord.h"
#include "td/core/Numeric.h"
#include "td/defs/Ids.h"

namespace td::defs {

// One group of enemies in a level: `count` enemies of one type, the first one
// appears `startAtSeconds` after the level starts, then one every `intervalSeconds`.
struct WaveDefinition {
    td::core::Scalar startAtSeconds = 0;
    EnemyId enemyId;
    int count = 1;
    td::core::Scalar intervalSeconds = 1;

    WaveDefinition(td::core::Scalar startAt, EnemyId enemy, int cnt, td::core::Scalar interval)
        : startAtSeconds(startAt), enemyId(std::move(enemy)), count(cnt), intervalSeconds(interval) {}
};

// A level: the map, the road enemies walk along, the economy and the waves.
// The map is a rectangle of `width` x `height` cells in "offset rows": row r
// starts at q = -(r / 2), so rows look straight on the screen.
// The road lists cells from the enemy spawn (front) to the goal (back).
class LevelDefinition {
public:
    LevelDefinition(LevelId id, std::string name) : id(std::move(id)), name(std::move(name)) {}

    // Is the cell part of the map?
    bool containsCell(td::core::HexCoord cell) const;
    // All cells of the map in a stable order (row by row).
    std::vector<td::core::HexCoord> cells() const;
    bool isRoad(td::core::HexCoord cell) const;

    LevelId id;
    std::string name;
    int width = 0;
    int height = 0;
    std::vector<td::core::HexCoord> road;
    int startCoins = 0;
    int lives = 1;
    std::vector<WaveDefinition> waves;
};

}  // namespace td::defs
