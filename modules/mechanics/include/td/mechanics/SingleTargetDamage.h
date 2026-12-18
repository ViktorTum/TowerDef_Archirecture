#pragma once
#include "td/mechanics/IMechanic.h"

namespace td::mechanics {

class SingleTargetDamage : public IDamageMechanic {
public:
    td::core::MechanicId getId() const override;
    std::string getKind() const override { return "damage"; }
    td::core::Scalar computeDamage(td::core::Scalar base, td::core::Scalar resistance) const override;
};

}
