#pragma once
#include "td/mechanics/IMechanic.h"

namespace td::mechanics {

// id "hitscan_fire": the shot reaches its target at once, no flying projectile.
class HitscanFire : public IMechanic {
public:
    td::core::MechanicId getId() const override;
    std::string getKind() const override { return "fire"; }
};

}  // namespace td::mechanics
