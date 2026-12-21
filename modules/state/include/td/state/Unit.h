#pragma once
#include <utility>

#include "td/core/Numeric.h"
#include "td/core/Vec2.h"
#include "td/defs/Ids.h"

namespace td::state {

class Unit {
public:
    Unit(int id, int ownerId, td::defs::StructureId ownerType, td::core::Scalar progress, td::core::Vec2 position,
         td::core::Scalar maxHealth, td::core::Scalar damage)
        : id_(id),
          ownerId_(ownerId),
          ownerType_(std::move(ownerType)),
          progress_(progress),
          position_(position),
          health_(maxHealth),
          maxHealth_(maxHealth),
          damage_(damage) {}

    int id() const { return id_; }
    int ownerId() const { return ownerId_; }
    const td::defs::StructureId& ownerType() const { return ownerType_; }
    td::core::Scalar progress() const { return progress_; }
    td::core::Vec2 position() const { return position_; }
    td::core::Scalar health() const { return health_; }
    td::core::Scalar maxHealth() const { return maxHealth_; }
    td::core::Scalar damage() const { return damage_; }
    int attackCooldown() const { return attackCooldown_; }
    void setAttackCooldown(int ticks) { attackCooldown_ = ticks < 0 ? 0 : ticks; }

    void takeDamage(td::core::Scalar amount) {
        if (amount > 0) health_ -= amount;
    }
    bool isDead() const { return health_ <= 0; }

private:
    int id_;
    int ownerId_;
    td::defs::StructureId ownerType_;
    td::core::Scalar progress_;
    td::core::Vec2 position_;
    td::core::Scalar health_;
    td::core::Scalar maxHealth_;
    td::core::Scalar damage_;
    int attackCooldown_ = 0;
};
}
