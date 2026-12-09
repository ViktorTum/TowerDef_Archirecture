#pragma once
#include "td/defs/StructureType.h"
#include "td/validation/IValidator.h"

namespace td::validation {

// A tower needs: cost >= 1, a damage type, known mechanics, and the parameters
// "damage" > 0, "range" > 0, "cooldown" >= one tick (0.05 s).
class StructureTypeValidator : public IValidator<td::defs::StructureType> {
public:
    td::core::DiagnosticList validate(const td::defs::StructureType& object,
                                      const ValidationContext& ctx) const override;
};

}  // namespace td::validation
