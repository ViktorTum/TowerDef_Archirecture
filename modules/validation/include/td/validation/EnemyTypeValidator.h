#pragma once
#include "td/defs/EnemyType.h"
#include "td/validation/IValidator.h"

namespace td::validation {

// health > 0, speed > 0, reward >= 0, every resistance in [0, 1].
class EnemyTypeValidator : public IValidator<td::defs::EnemyType> {
public:
    td::core::DiagnosticList validate(const td::defs::EnemyType& object,
                                      const ValidationContext& ctx) const override;
};

}  // namespace td::validation
