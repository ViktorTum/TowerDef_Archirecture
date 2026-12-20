#include "td/mechanics/ProjectileFire.h"

namespace td::mechanics {

td::core::MechanicId ProjectileFire::getId() const {
    return td::core::MechanicId::tryParse("projectile_fire").value();
}

}
