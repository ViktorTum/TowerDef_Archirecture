#include "td/api/GameSession.h"

#include <map>
#include <optional>

#include "td/api/EngineApi.h"
#include "td/commands/BuildCommand.h"
#include "td/core/Diagnostic.h"
#include "td/spatial/HexLayout.h"
#include "td/validation/ProjectValidator.h"

namespace td::api {

namespace {

using td::core::HexCoord;

constexpr const char* kLevelId = "level_1";

std::string describe(const td::core::Diagnostic& d) {
    return d.fieldPath().empty() ? d.message() : d.fieldPath() + ": " + d.message();
}

td::defs::GameProject toProject(const LevelConfig& c, std::vector<std::string>& problems) {
    using namespace td::defs;
    GameProject project(c.name);

    auto note = [&](const td::core::Diagnostic& d) { problems.push_back(describe(d)); };
    auto noteIfFailed = [&](const td::core::Result<void>& r) {
        if (!r.isOk()) note(r.error());
    };

    const auto hitscan = td::core::MechanicId::tryParse("hitscan_fire").value();
    const auto projectile = td::core::MechanicId::tryParse("projectile_fire").value();
    const auto damage = td::core::MechanicId::tryParse("single_target_damage").value();

    for (const StructureDef& s : c.structures) {
        const auto id = StructureId::tryParse(s.id);
        if (!id.isOk()) {
            problems.push_back("structures." + s.id + ": invalid id (use a-z, 0-9, _)");
            continue;
        }
        std::map<std::string, td::core::Scalar> params;
        bool flies = false;
        if (s.kind == "barricade") {
            params = {{"hp", s.hp}};
            if (s.unitHp != 0) {
                params["unitHp"] = s.unitHp;
                params["unitDamage"] = s.unitDamage;
            }
        } else if (s.kind == "spawner") {
            params = {{"hp", s.hp},
                      {"unitHp", s.unitHp},
                      {"unitDamage", s.unitDamage},
                      {"unitCount", static_cast<td::core::Scalar>(s.unitCount)},
                      {"spawnInterval", s.spawnInterval}};
        } else if (s.kind == "tower") {
            params = {{"damage", s.damage}, {"range", s.range}, {"cooldown", s.interval}};
            flies = s.projectileSpeed != 0;
            if (flies) params["projectileSpeed"] = s.projectileSpeed;
            if (s.splashRadius != 0) params["splashRadius"] = s.splashRadius;
        } else {
            problems.push_back("structures." + s.id + ".kind: must be tower, barricade or spawner");
            continue;
        }
        noteIfFailed(project.addStructure(StructureType(
            id.value(), s.kind, s.cost, "physical", flies ? projectile : hitscan, damage, params)));
    }

    for (const EnemyDef& e : c.enemies) {
        const auto id = EnemyId::tryParse(e.id);
        if (!id.isOk()) {
            problems.push_back("enemies." + e.id + ": invalid id (use a-z, 0-9, _)");
            continue;
        }
        std::optional<DodgeSkill> dodge;
        if (e.canDodge) dodge = DodgeSkill{e.dodgeReaction, e.dodgeDistance, e.dodgeCooldown};
        noteIfFailed(project.addEnemy(EnemyType(id.value(), e.health, e.speed, e.reward, {}, dodge, e.damage)));
    }

    LevelDefinition level(LevelId::tryParse(kLevelId).value(), c.name);
    level.width = c.width;
    level.height = c.height;
    for (const CellView& cell : c.road) level.road.emplace_back(cell.q, cell.r);
    level.startCoins = c.startCoins;
    level.lives = c.goalHealth;
    for (std::size_t i = 0; i < c.waves.size(); ++i) {
        const WaveDef& w = c.waves[i];
        const auto enemy = EnemyId::tryParse(w.enemy);
        if (!enemy.isOk()) {
            problems.push_back("levels." + std::string(kLevelId) + ".waves[" + std::to_string(i) +
                               "].enemy: unknown enemy \"" + w.enemy + "\"");
            continue;
        }
        level.waves.emplace_back(w.startAt, enemy.value(), w.count, w.interval);
    }
    for (std::size_t i = 0; i < c.placed.size(); ++i) {
        const PlacedDef& item = c.placed[i];
        const auto id = StructureId::tryParse(item.id);
        if (!id.isOk()) {
            problems.push_back("placed[" + std::to_string(i) + "].id: invalid id");
            continue;
        }
        level.placed.push_back({id.value(), HexCoord(item.q, item.r)});
    }
    noteIfFailed(project.addLevel(level));
    return project;
}

LevelInfo makeInfo(const LevelConfig& c, const td::defs::LevelDefinition& level) {
    LevelInfo info;
    info.name = c.name;
    for (const HexCoord& cell : level.cells()) info.mapCells.push_back({cell.q(), cell.r()});
    info.cells = static_cast<int>(info.mapCells.size());
    for (const HexCoord& cell : level.road) info.road.push_back({cell.q(), cell.r()});
    info.roadLength = static_cast<int>(info.road.size());
    info.structures = static_cast<int>(c.structures.size());
    info.enemies = static_cast<int>(c.enemies.size());
    info.waves = static_cast<int>(c.waves.size());
    info.startCoins = c.startCoins;
    info.goalHealth = c.goalHealth;
    info.structureDefs = c.structures;
    info.enemyDefs = c.enemies;
    return info;
}
}

struct GameSession::Impl {
    LevelInfo info;
    std::unique_ptr<EngineApi> api;
    std::vector<std::string> messages;
};

GameSession::GameSession() : impl_(std::make_unique<Impl>()) {}
GameSession::~GameSession() = default;

std::vector<std::string> GameSession::loadLevel(const LevelConfig& level) {
    std::vector<std::string> problems;
    td::defs::GameProject project = toProject(level, problems);
    if (!problems.empty()) return problems;

    const auto mechanics = td::mechanics::MechanicRegistry::withBuiltIns();
    const td::validation::ValidationContext ctx(project, mechanics.ids());
    for (const auto& d : td::validation::ProjectValidator().validate(project, ctx)) {
        if (d.severity() == td::core::Severity::Error) problems.push_back(describe(d));
    }
    if (!problems.empty()) return problems;

    const auto levelDefinition = project.findLevel(td::defs::LevelId::tryParse(kLevelId).value());
    auto fresh = std::make_unique<Impl>();
    fresh->info = makeInfo(level, levelDefinition.value());
    fresh->api = std::make_unique<EngineApi>(std::move(project), mechanics);
    const auto started = fresh->api->startLevel(kLevelId);
    if (!started.isOk()) return {describe(started.error())};

    impl_ = std::move(fresh);
    return {};
}

LevelInfo GameSession::levelInfo() const { return impl_->info; }

std::string GameSession::build(const std::string& structureId, int q, int r) {
    if (!impl_->api) return "no level is loaded";
    const auto id = td::defs::StructureId::tryParse(structureId);
    if (!id.isOk()) return "invalid structure id \"" + structureId + "\"";
    impl_->api->submitCommand(std::make_shared<td::commands::BuildCommand>(id.value(), HexCoord(q, r)));
    return "";
}

void GameSession::update(double deltaSeconds) {
    impl_->messages.clear();
    if (!impl_->api) return;
    impl_->api->advance(deltaSeconds);
    for (const auto& problem : impl_->api->takeRejections()) impl_->messages.push_back(problem.message());
}

void GameSession::tick() { update(0.05); }

Snapshot GameSession::snapshot() const {
    Snapshot out;
    out.messages = impl_->messages;
    if (!impl_->api) return out;
    const auto result = impl_->api->getSnapshot();
    if (!result.isOk()) return out;
    const td::state::RenderSnapshot& s = result.value();

    out.tick = s.tick();
    out.coins = s.coins();
    out.lives = s.lives();
    out.outcome = td::state::toString(s.outcome());
    for (const auto& e : s.enemies()) {
        const td::core::Vec2 p = e.position();
        out.enemies.push_back({e.id(), e.typeId().str(), p.x(), p.y(), e.health(), e.maxHealth(), e.heading(), e.isDodging()});
    }
    for (const auto& st : s.structures()) {
        const td::core::Vec2 p = td::spatial::HexLayout::toPlane(st.cell());
        out.structures.push_back({st.id(), st.typeId().str(), st.cell().q(), st.cell().r(), p.x(), p.y(), st.facing(),
                                  st.health(), st.maxHealth()});
    }
    for (const auto& u : s.units()) {
        const td::core::Vec2 p = u.position();
        out.units.push_back({u.id(), u.ownerType().str(), p.x(), p.y(), u.health(), u.maxHealth()});
    }
    for (const auto& pr : s.projectiles()) {
        const td::core::Vec2 p = pr.position();
        out.projectiles.push_back({pr.id(), pr.towerType().str(), p.x(), p.y(), pr.angle()});
    }
    return out;
}
}
