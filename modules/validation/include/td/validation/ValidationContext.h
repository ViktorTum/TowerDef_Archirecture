#pragma once
#include <set>

#include "td/core/ConfigId.h"
#include "td/defs/GameProject.h"

namespace td::validation {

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

}
