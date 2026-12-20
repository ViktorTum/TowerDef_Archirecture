#pragma once
#include <cmath>
#include <utility>

#include "td/core/Numeric.h"
#include "td/core/Vec2.h"
#include "td/defs/Ids.h"

namespace td::state {

class Projectile {
public:
    Projectile(int id, int towerId, int targetId, td::defs::StructureId towerType,
               td::core::Vec2 position, td::core::Vec2 velocity, int ticksLeft)
        : id_(id),
          towerId_(towerId),
          targetId_(targetId),
          towerType_(std::move(towerType)),
          position_(position),
          velocity_(velocity),
          ticksLeft_(ticksLeft) {}

    int id() const { return id_; }
    int towerId() const { return towerId_; }
    int targetId() const { return targetId_; }
    const td::defs::StructureId& towerType() const { return towerType_; }
    td::core::Vec2 position() const { return position_; }
    td::core::Vec2 velocity() const { return velocity_; }
    int ticksLeft() const { return ticksLeft_; }

    void move() {
        position_ = position_ + velocity_;
        --ticksLeft_;
    }

    bool expired() const { return ticksLeft_ <= 0; }
    td::core::Scalar angle() const { return std::atan2(velocity_.y(), velocity_.x()); }

private:
    int id_;
    int towerId_;
    int targetId_;
    td::defs::StructureId towerType_;
    td::core::Vec2 position_;
    td::core::Vec2 velocity_;
    int ticksLeft_;
};

}
