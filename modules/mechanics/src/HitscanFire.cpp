#include "td/mechanics/HitscanFire.h"

namespace td::mechanics {

td::core::MechanicId HitscanFire::getId() const {
    return td::core::MechanicId::tryParse("hitscan_fire").value();
}

}  // namespace td::mechanics
