#include "td/validation/ProjectValidator.h"

#include "td/core/Diagnostic.h"
#include "td/validation/EnemyTypeValidator.h"
#include "td/validation/LevelValidator.h"
#include "td/validation/StructureTypeValidator.h"

namespace td::validation {

using td::core::Diagnostic;
using td::core::DiagnosticList;

DiagnosticList ProjectValidator::validate(const td::defs::GameProject& project,
                                          const ValidationContext& ctx) const {
    DiagnosticList out;
    if (project.structures().size() == 0)
        out.add(Diagnostic::error("empty", "structures", "at least one structure is required"));
    if (project.enemies().size() == 0)
        out.add(Diagnostic::error("empty", "enemies", "at least one enemy is required"));
    if (project.levels().size() == 0)
        out.add(Diagnostic::error("empty", "levels", "at least one level is required"));

    const StructureTypeValidator structureValidator;
    const EnemyTypeValidator enemyValidator;
    const LevelValidator levelValidator;
    for (const auto& item : project.structures()) out.merge(structureValidator.validate(item.second, ctx));
    for (const auto& item : project.enemies()) out.merge(enemyValidator.validate(item.second, ctx));
    for (const auto& item : project.levels()) out.merge(levelValidator.validate(item.second, ctx));
    return out;
}

}  // namespace td::validation
