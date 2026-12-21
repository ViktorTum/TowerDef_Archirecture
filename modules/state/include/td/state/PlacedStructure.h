#pragma once
#include "td/core/HexCoord.h"
#include "td/core/Numeric.h"
#include "td/defs/Ids.h"

namespace td::state {

class PlacedStructure {
public:
    PlacedStructure(int id, td::defs::StructureId typeId, td::core::HexCoord cell, td::core::Scalar maxHealth = 0)
        : id_(id), typeId_(std::move(typeId)), cell_(cell), cooldownTicksLeft_(0), facing_(0),
          health_(maxHealth), maxHealth_(maxHealth) {}

    int id() const { return id_; }
    const td::defs::StructureId& typeId() const { return typeId_; }
    td::core::HexCoord cell() const { return cell_; }
    int cooldownTicksLeft() const { return cooldownTicksLeft_; }
    void setCooldownTicksLeft(int ticks) { cooldownTicksLeft_ = ticks < 0 ? 0 : ticks; }
    td::core::Scalar facing() const { return facing_; }
    void setFacing(td::core::Scalar angle) { facing_ = angle; }

    td::core::Scalar health() const { return health_; }
    td::core::Scalar maxHealth() const { return maxHealth_; }
    void takeDamage(td::core::Scalar amount) {
        if (amount > 0) health_ -= amount;
    }
    bool isDestroyed() const { return maxHealth_ > 0 && health_ <= 0; }

private:
    int id_;
    td::defs::StructureId typeId_;
    td::core::HexCoord cell_;
    int cooldownTicksLeft_;
    td::core::Scalar facing_;
    td::core::Scalar health_;
    td::core::Scalar maxHealth_;
};
}
