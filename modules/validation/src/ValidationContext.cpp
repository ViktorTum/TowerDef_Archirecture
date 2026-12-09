#include "td/validation/ValidationContext.h"

namespace td::validation {

bool ValidationContext::hasMechanic(const td::core::MechanicId& id) const {
    return knownMechanicIds_.count(id) != 0;
}

}  // namespace td::validation
