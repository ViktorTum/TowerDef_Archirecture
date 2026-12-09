#pragma once
#include "td/mechanics/IMechanic.h"

namespace td::mechanics {

// id "single_target_damage": damage = base * (1 - resistance).
class SingleTargetDamage : public IDamageMechanic {
public:
    td::core::MechanicId getId() const override;
    std::string getKind() const override { return "damage"; }
    td::core::Scalar computeDamage(td::core::Scalar base, td::core::Scalar resistance) const override;
};

}  // namespace td::mechanics
