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

    int attackCooldown() const { return attackCooldown_; }
    void setAttackCooldown(int ticks) { attackCooldown_ = ticks < 0 ? 0 : ticks; }

    td::core::HexCoord currentCell() const;
    td::core::Vec2 position() const;
    td::core::Vec2 positionAfter(td::core::Scalar distance) const;
    td::core::Scalar heading() const;
    td::core::Vec2 normal() const;

    td::core::Scalar sideOffset() const { return sideOffset_; }
    td::core::Scalar sideTarget() const { return sideTarget_; }
    int dodgeCooldown() const { return dodgeCooldown_; }
    bool isDodging() const { return sideTarget_ != 0; }
    bool canDodge() const { return dodgeCooldown_ == 0; }

    void startDodge(td::core::Scalar side, int cooldownTicks);
    void updateSide(td::core::Scalar rushStep, td::core::Scalar returnStep);

private:
    int id_;
    td::defs::EnemyId typeId_;
    td::core::Scalar health_;
    td::core::Scalar maxHealth_;
    std::vector<td::core::HexCoord> route_;
    td::core::Scalar progress_;
    td::core::Scalar sideOffset_;
    td::core::Scalar sideTarget_;
    int dodgeCooldown_;
    int attackCooldown_ = 0;

    td::core::Vec2 roadPointAt(td::core::Scalar progress) const;
    td::core::Vec2 directionAt(td::core::Scalar progress) const;
};
}
