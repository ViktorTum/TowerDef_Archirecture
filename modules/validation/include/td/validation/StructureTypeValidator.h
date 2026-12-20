#pragma once
#include "td/defs/StructureType.h"
#include "td/validation/IValidator.h"

namespace td::validation {

class StructureTypeValidator : public IValidator<td::defs::StructureType> {
public:
    td::core::DiagnosticList validate(const td::defs::StructureType& object,
                                      const ValidationContext& ctx) const override;
};

}
