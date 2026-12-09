#pragma once
#include <vector>

#include "td/core/HexCoord.h"
#include "td/core/Numeric.h"
#include "td/core/Vec2.h"
#include "td/defs/Ids.h"

namespace td::state {

// One enemy on the field. It walks along `route` (a list of cells); `progress`
// is how many cells it has covered: 2.5 means halfway between route[2] and route[3].
class Enemy {
public:
    // route must not be empty (std::invalid_argument otherwise).
    Enemy(int id, td::defs::EnemyId typeId, td::core::Scalar maxHealth,
          std::vector<td::core::HexCoord> route);

    int id() const { return id_; }
    const td::defs::EnemyId& typeId() const { return typeId_; }
    td::core::Scalar health() const { return health_; }
    td::core::Scalar maxHealth() const { return maxHealth_; }
    td::core::Scalar progress() const { return progress_; }
    const std::vector<td::core::HexCoord>& route() const { return route_; }

    void takeDamage(td::core::Scalar amount);  // negative amounts are ignored
    bool isDead() const { return health_ <= 0; }

    // Moves along the route by `distance` cells; never past the last cell.
    void advance(td::core::Scalar distance);
    bool reachedGoal() const;

    td::core::HexCoord currentCell() const;  // the cell the enemy is in (rounded down)
    td::core::Vec2 position() const;         // exact place in the plane

private:
    int id_;
    td::defs::EnemyId typeId_;
    td::core::Scalar health_;
    td::core::Scalar maxHealth_;
    std::vector<td::core::HexCoord> route_;
    td::core::Scalar progress_;
};

}  // namespace td::state
