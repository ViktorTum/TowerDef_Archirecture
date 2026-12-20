#pragma once
#include "td/core/HexCoord.h"
#include "td/core/Numeric.h"
#include "td/defs/Ids.h"

namespace td::state {

class PlacedStructure {
public:
    PlacedStructure(int id, td::defs::StructureId typeId, td::core::HexCoord cell)
        : id_(id), typeId_(std::move(typeId)), cell_(cell), cooldownTicksLeft_(0), facing_(0) {}

    int id() const { return id_; }
    const td::defs::StructureId& typeId() const { return typeId_; }
    td::core::HexCoord cell() const { return cell_; }
    int cooldownTicksLeft() const { return cooldownTicksLeft_; }
    void setCooldownTicksLeft(int ticks) { cooldownTicksLeft_ = ticks < 0 ? 0 : ticks; }
    td::core::Scalar facing() const { return facing_; }
    void setFacing(td::core::Scalar angle) { facing_ = angle; }

private:
    int id_;
    td::defs::StructureId typeId_;
    td::core::HexCoord cell_;
    int cooldownTicksLeft_;
    td::core::Scalar facing_;
};

}
