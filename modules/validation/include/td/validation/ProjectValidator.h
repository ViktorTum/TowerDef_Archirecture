#pragma once
#include "td/defs/GameProject.h"
#include "td/validation/IValidator.h"

namespace td::validation {

class ProjectValidator : public IValidator<td::defs::GameProject> {
public:
    td::core::DiagnosticList validate(const td::defs::GameProject& object,
                                      const ValidationContext& ctx) const override;
};

}
