#include "td/mechanics/SingleTargetDamage.h"

#include <algorithm>

namespace td::mechanics {

td::core::MechanicId SingleTargetDamage::getId() const {
    return td::core::MechanicId::tryParse("single_target_damage").value();
}

td::core::Scalar SingleTargetDamage::computeDamage(td::core::Scalar base,
                                                   td::core::Scalar resistance) const {
    const td::core::Scalar r = std::min<td::core::Scalar>(1, std::max<td::core::Scalar>(0, resistance));
    return std::max<td::core::Scalar>(0, base) * (1 - r);
}

}  // namespace td::mechanics
