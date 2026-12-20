#pragma once
#include "td/defs/LevelDefinition.h"
#include "td/validation/IValidator.h"

namespace td::validation {

class LevelValidator : public IValidator<td::defs::LevelDefinition> {
public:
    td::core::DiagnosticList validate(const td::defs::LevelDefinition& object,
                                      const ValidationContext& ctx) const override;
};

}
