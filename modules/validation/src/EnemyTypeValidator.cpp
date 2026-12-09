#include "td/validation/EnemyTypeValidator.h"

#include <cmath>

#include "td/core/Diagnostic.h"

namespace td::validation {

using td::core::Diagnostic;
using td::core::DiagnosticList;

DiagnosticList EnemyTypeValidator::validate(const td::defs::EnemyType& e,
                                            const ValidationContext&) const {
    DiagnosticList out;
    const std::string at = "enemies." + e.id().str();
    if (!(std::isfinite(e.maxHealth()) && e.maxHealth() > 0))
        out.add(Diagnostic::error("outOfRange", at + ".maxHealth", "health must be greater than 0"));
    if (!(std::isfinite(e.speed()) && e.speed() > 0))
        out.add(Diagnostic::error("outOfRange", at + ".speed", "speed must be greater than 0"));
    if (e.reward() < 0)
        out.add(Diagnostic::error("outOfRange", at + ".reward", "reward must not be negative"));
    for (const auto& r : e.resistances()) {
        if (!(std::isfinite(r.second) && r.second >= 0 && r.second <= 1))
            out.add(Diagnostic::error("outOfRange", at + ".resistances." + r.first,
                                      "resistance must be between 0 and 1"));
    }
    return out;
}

}  // namespace td::validation
