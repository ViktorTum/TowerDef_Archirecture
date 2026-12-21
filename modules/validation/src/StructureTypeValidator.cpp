#include "td/validation/StructureTypeValidator.h"

#include <cmath>

#include "td/core/Diagnostic.h"

namespace td::validation {

using td::core::Diagnostic;
using td::core::DiagnosticList;

namespace {

constexpr double kMinCooldown = 0.05;

void requirePositive(DiagnosticList& out, const td::defs::StructureType& s, const char* name,
                     double minimum) {
    const std::string path = "structures." + s.id().str() + ".params." + name;
    const auto r = s.getParam(name);
    if (!r.isOk()) {
        out.add(Diagnostic::error("missingParam", path, std::string("parameter \"") + name + "\" is required"));
        return;
    }
    const double v = r.value();
    if (!std::isfinite(v) || v < minimum || v <= 0)
        out.add(Diagnostic::error("outOfRange", path,
                                  std::string("\"") + name + "\" must be at least " + std::to_string(minimum)));
}
}

DiagnosticList StructureTypeValidator::validate(const td::defs::StructureType& s,
                                                const ValidationContext& ctx) const {
    DiagnosticList out;
    const std::string at = "structures." + s.id().str();

    if (s.kind().empty()) out.add(Diagnostic::error("emptyKind", at + ".kind", "kind must not be empty"));
    if (s.getCost() < 1) out.add(Diagnostic::error("outOfRange", at + ".cost", "cost must be at least 1"));
    if (s.damageType().empty())
        out.add(Diagnostic::error("emptyDamageType", at + ".damageType", "damage type must not be empty"));

    if (!ctx.hasMechanic(s.fireMechanicId()))
        out.add(Diagnostic::error("unknownMechanic", at + ".fireMechanic",
                                  "unknown mechanic \"" + s.fireMechanicId().str() + "\""));
    if (!ctx.hasMechanic(s.damageMechanicId()))
        out.add(Diagnostic::error("unknownMechanic", at + ".damageMechanic",
                                  "unknown mechanic \"" + s.damageMechanicId().str() + "\""));

    if (s.kind() == "barricade") {
        requirePositive(out, s, "hp", 0);
        if (s.getParam("unitHp").isOk()) {
            requirePositive(out, s, "unitHp", 0);
            requirePositive(out, s, "unitDamage", 0);
        }
    } else if (s.kind() == "spawner") {
        requirePositive(out, s, "hp", 0);
        requirePositive(out, s, "unitHp", 0);
        requirePositive(out, s, "unitDamage", 0);
        requirePositive(out, s, "unitCount", 1);
        requirePositive(out, s, "spawnInterval", kMinCooldown);
    } else {
        requirePositive(out, s, "damage", 0);
        requirePositive(out, s, "range", 0);
        requirePositive(out, s, "cooldown", kMinCooldown);
        if (s.fireMechanicId().str() == "projectile_fire") requirePositive(out, s, "projectileSpeed", 0);
        if (s.getParam("splashRadius").isOk()) requirePositive(out, s, "splashRadius", 0);
    }
    return out;
}
}
