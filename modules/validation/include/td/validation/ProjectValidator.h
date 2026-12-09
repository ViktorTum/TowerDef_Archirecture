#pragma once
#include "td/defs/GameProject.h"
#include "td/validation/IValidator.h"

namespace td::validation {

// Runs the structure, enemy and level validators over the whole project and
// merges what they find. The project needs at least one structure, one enemy
// and one level.
class ProjectValidator : public IValidator<td::defs::GameProject> {
public:
    td::core::DiagnosticList validate(const td::defs::GameProject& object,
                                      const ValidationContext& ctx) const override;
};

}  // namespace td::validation
