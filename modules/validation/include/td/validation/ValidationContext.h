#pragma once
#include <set>

#include "td/core/ConfigId.h"
#include "td/defs/GameProject.h"

namespace td::validation {

// What a validator needs to know besides the object it checks: the project (to
// resolve references such as "this wave uses enemy X") and the ids of the
// mechanics that exist. The project must outlive the context.
class ValidationContext {
public:
    ValidationContext(const td::defs::GameProject& project,
                      std::set<td::core::MechanicId> knownMechanicIds)
        : project_(&project), knownMechanicIds_(std::move(knownMechanicIds)) {}

    const td::defs::GameProject& project() const { return *project_; }
    bool hasMechanic(const td::core::MechanicId& id) const;

private:
    const td::defs::GameProject* project_;
    std::set<td::core::MechanicId> knownMechanicIds_;
};

}  // namespace td::validation
