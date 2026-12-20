#pragma once
#include "td/defs/EnemyType.h"
#include "td/validation/IValidator.h"

namespace td::validation {

class EnemyTypeValidator : public IValidator<td::defs::EnemyType> {
public:
    td::core::DiagnosticList validate(const td::defs::EnemyType& object,
                                      const ValidationContext& ctx) const override;
};

}
