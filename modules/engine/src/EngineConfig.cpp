#include "td/engine/EngineConfig.h"

#include <set>

#include "td/commands/Placement.h"
#include "td/core/Diagnostic.h"
#include "td/spatial/RoutePlanner.h"
#include "td/validation/ProjectValidator.h"

namespace td::engine {

using td::core::Diagnostic;
using td::core::Result;

namespace {
using Ptr = std::shared_ptr<const EngineConfig>;
Result<Ptr> fail(Diagnostic d) { return Result<Ptr>::failure(std::move(d)); }
}

Result<Ptr> EngineConfig::create(const td::defs::GameProject& project, const td::defs::LevelId& levelId,
                                 const td::mechanics::MechanicRegistry& mechanics,
                                 td::core::Scalar dtSeconds) {
    const auto level = project.findLevel(levelId);
    if (!level.isOk()) return fail(level.error());

    const td::validation::ValidationContext ctx(project, mechanics.ids());
    const td::core::DiagnosticList problems = td::validation::ProjectValidator().validate(project, ctx);
    if (problems.hasErrors()) return fail(problems.errors().front());

    const auto step = td::core::FixedTimeStep::create(dtSeconds);
    if (!step.isOk()) return fail(step.error());

    std::shared_ptr<EngineConfig> cfg(new EngineConfig(project, level.value(), step.value()));

    const auto& road = cfg->level_.road;
    const auto route = td::spatial::RoutePlanner(td::spatial::HexGrid::roadOf(cfg->level_))
                           .plan(road.front(), road.back());
    if (!route.isOk())
        return fail(Diagnostic::error(route.error().code(), "levels." + levelId.str() + ".road",
                                      route.error().message()));
    cfg->route_ = route.value();

    const auto attack = cfg->step_.intervalToTicks(1.0);
    if (!attack.isOk()) return fail(attack.error());
    cfg->attackTicks_ = static_cast<int>(attack.value().value());

    for (const auto& item : project.structures()) {
        const td::defs::StructureType& type = item.second;
        const std::string at = "structures." + type.id().str();

        const auto fire = mechanics.find(type.fireMechanicId());
        if (!fire.isOk() || fire.value()->getKind() != "fire")
            return fail(Diagnostic::error("wrongMechanicKind", at + ".fireMechanic",
                                          "\"" + type.fireMechanicId().str() + "\" is not a fire mechanic"));
        TowerStats stats;
        stats.damageMechanic = mechanics.findDamage(type.damageMechanicId());
        if (!stats.damageMechanic)
            return fail(Diagnostic::error("wrongMechanicKind", at + ".damageMechanic",
                                          "\"" + type.damageMechanicId().str() + "\" is not a damage mechanic"));

        stats.damage = type.getParam("damage").valueOr(0);
        stats.range = type.getParam("range").valueOr(0);
        const auto cooldown = cfg->step_.intervalToTicks(type.getParam("cooldown").valueOr(1));
        if (!cooldown.isOk()) return fail(cooldown.error());
        stats.cooldownTicks = static_cast<int>(cooldown.value().value());
        stats.damageType = type.damageType();
        if (type.fireMechanicId().str() == "projectile_fire")
            stats.projectileSpeed = type.getParam("projectileSpeed").valueOr(0) * cfg->step_.seconds();
        stats.kind = type.kind();
        stats.splashRadius = type.getParam("splashRadius").valueOr(0);
        stats.unitHealth = type.getParam("unitHp").valueOr(0);
        stats.unitDamage = type.getParam("unitDamage").valueOr(0);
        stats.unitCount = static_cast<int>(type.getParam("unitCount").valueOr(0));
        const auto spawn = cfg->step_.intervalToTicks(type.getParam("spawnInterval").valueOr(1));
        if (!spawn.isOk()) return fail(spawn.error());
        stats.spawnTicks = static_cast<int>(spawn.value().value());
        cfg->towers_.emplace(type.id(), std::move(stats));
    }

    for (const auto& item : project.enemies()) {
        const auto& skill = item.second.dodge();
        if (!skill) continue;
        const auto cooldown = cfg->step_.intervalToTicks(skill->cooldownSeconds);
        if (!cooldown.isOk()) return fail(cooldown.error());
        DodgeStats dodge;
        dodge.reaction = skill->reactionRadius;
        dodge.sidestep = skill->sidestep;
        dodge.cooldownTicks = static_cast<int>(cooldown.value().value());
        cfg->dodgers_.emplace(item.second.id(), dodge);
    }

    for (const auto& wave : cfg->level_.waves) {
        std::vector<std::int64_t> ticks;
        for (int i = 0; i < wave.count; ++i) {
            const auto t = cfg->step_.delayToTicks(wave.startAtSeconds + i * wave.intervalSeconds);
            if (!t.isOk()) return fail(t.error());
            ticks.push_back(t.value().value());
        }
        cfg->totalEnemies_ += wave.count;
        cfg->spawnTicks_.push_back(std::move(ticks));
    }
    std::set<td::core::HexCoord> taken;
    for (std::size_t i = 0; i < cfg->level_.placed.size(); ++i) {
        const auto& item = cfg->level_.placed[i];
        const std::string at = "levels." + levelId.str() + ".placed[" + std::to_string(i) + "]";
        const auto* type = cfg->project_.structures().find(item.structureId);
        if (type == nullptr) return fail(Diagnostic::error("unknownStructure", at, "unknown structure"));
        const auto allowed = td::commands::checkPlacement(cfg->level_, cfg->route_, *type, item.cell);
        if (!allowed.isOk()) return fail(Diagnostic::error(allowed.error().code(), at, allowed.error().message()));
        if (!taken.insert(item.cell).second) return fail(Diagnostic::error("occupied", at, "the cell is used twice"));
    }
    return Result<Ptr>::success(Ptr(std::move(cfg)));
}

const TowerStats* EngineConfig::towerStats(const td::defs::StructureId& id) const {
    const auto it = towers_.find(id);
    return it == towers_.end() ? nullptr : &it->second;
}

const DodgeStats* EngineConfig::dodgeStats(const td::defs::EnemyId& id) const {
    const auto it = dodgers_.find(id);
    return it == dodgers_.end() ? nullptr : &it->second;
}
}
