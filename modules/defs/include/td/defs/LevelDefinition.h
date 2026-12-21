#pragma once
#include <string>
#include <utility>
#include <vector>

#include "td/core/HexCoord.h"
#include "td/core/Numeric.h"
#include "td/defs/Ids.h"

namespace td::defs {

struct WaveDefinition {
    td::core::Scalar startAtSeconds = 0;
    EnemyId enemyId;
    int count = 1;
    td::core::Scalar intervalSeconds = 1;

    WaveDefinition(td::core::Scalar startAt, EnemyId enemy, int cnt, td::core::Scalar interval)
        : startAtSeconds(startAt), enemyId(std::move(enemy)), count(cnt), intervalSeconds(interval) {}
};

struct PlacedDefinition {
    StructureId structureId;
    td::core::HexCoord cell;
};

class LevelDefinition {
public:
    LevelDefinition(LevelId id, std::string name) : id(std::move(id)), name(std::move(name)) {}

    bool containsCell(td::core::HexCoord cell) const;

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
    std::vector<PlacedDefinition> placed;
};
}
