#pragma once
#include "td/defs/LevelDefinition.h"
#include "td/validation/IValidator.h"

namespace td::validation {

// Map 3..32 x 3..32; road of at least 2 cells inside the map, no repeats, each
// cell adjacent to the previous one; lives >= 1, coins >= 0; at least one wave;
// every wave uses an enemy that exists in the project, count >= 1, interval >= 0.05 s.
class LevelValidator : public IValidator<td::defs::LevelDefinition> {
public:
    td::core::DiagnosticList validate(const td::defs::LevelDefinition& object,
                                      const ValidationContext& ctx) const override;
};

}  // namespace td::validation
