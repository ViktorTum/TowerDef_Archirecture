#pragma once
#include <vector>

#include "td/core/HexCoord.h"
#include "td/core/Numeric.h"
#include "td/core/Vec2.h"
#include "td/defs/Ids.h"

namespace td::state {

class Enemy {
public:

    Enemy(int id, td::defs::EnemyId typeId, td::core::Scalar maxHealth,
          std::vector<td::core::HexCoord> route);

    int id() const { return id_; }
    const td::defs::EnemyId& typeId() const { return typeId_; }
    td::core::Scalar health() const { return health_; }
    td::core::Scalar maxHealth() const { return maxHealth_; }
    td::core::Scalar progress() const { return progress_; }
    const std::vector<td::core::HexCoord>& route() const { return route_; }

    void takeDamage(td::core::Scalar amount);
    bool isDead() const { return health_ <= 0; }

    void advance(td::core::Scalar distance);
    bool reachedGoal() const;

    td::core::HexCoord currentCell() const;
    td::core::Vec2 position() const;

private:
    int id_;
    td::defs::EnemyId typeId_;
    td::core::Scalar health_;
    td::core::Scalar maxHealth_;
    std::vector<td::core::HexCoord> route_;
    td::core::Scalar progress_;
};

}
