#include <algorithm>
#include <limits>

#include <catch2/catch_test_macros.hpp>

#include "td/validation/EnemyTypeValidator.h"
#include "td/validation/LevelValidator.h"
#include "td/validation/ProjectValidator.h"
#include "td/validation/StructureTypeValidator.h"

using namespace td::validation;
using namespace td::defs;
using td::core::DiagnosticList;
using td::core::HexCoord;
using td::core::MechanicId;

namespace {

MechanicId mech(const char* s) { return MechanicId::tryParse(s).value(); }
StructureId sid(const char* s) { return StructureId::tryParse(s).value(); }
EnemyId eid(const char* s) { return EnemyId::tryParse(s).value(); }
LevelId lid(const char* s) { return LevelId::tryParse(s).value(); }

std::set<MechanicId> knownMechanics() { return {mech("hitscan_fire"), mech("single_target_damage")}; }

StructureType goodTower() {
    return StructureType(sid("arrow_tower"), "tower", 50, "physical", mech("hitscan_fire"),
                         mech("single_target_damage"), {{"damage", 10}, {"range", 2.5}, {"cooldown", 0.5}});
}

LevelDefinition goodLevel() {
    LevelDefinition l(lid("level_1"), "First");
    l.width = 5;
    l.height = 3;
    l.road = {HexCoord(0, 0), HexCoord(1, 0), HexCoord(2, 0)};
    l.startCoins = 100;
    l.lives = 5;
    l.waves.emplace_back(1.0, eid("grunt"), 3, 1.0);
    return l;
}

GameProject goodProject() {
    GameProject p("demo");
    p.addStructure(goodTower());
    p.addEnemy(EnemyType(eid("grunt"), 30, 1.0, 5));
    p.addLevel(goodLevel());
    return p;
}

bool hasCode(const DiagnosticList& list, const std::string& code, const std::string& path = "") {
    return std::any_of(list.begin(), list.end(), [&](const td::core::Diagnostic& d) {
        return d.code() == code && (path.empty() || d.fieldPath() == path);
    });
}
}

TEST_CASE("a correct project has no diagnostics", "[validation]") {
    const GameProject p = goodProject();
    const ValidationContext ctx(p, knownMechanics());
    CHECK(ProjectValidator().validate(p, ctx).empty());
}

TEST_CASE("StructureTypeValidator reports an unknown mechanic", "[validation]") {
    const GameProject p = goodProject();
    const ValidationContext ctx(p, {mech("hitscan_fire")});
    const auto d = StructureTypeValidator().validate(goodTower(), ctx);
    CHECK(hasCode(d, "unknownMechanic", "structures.arrow_tower.damageMechanic"));
}

TEST_CASE("StructureTypeValidator checks cost and parameters", "[validation]") {
    const GameProject p = goodProject();
    const ValidationContext ctx(p, knownMechanics());
    const StructureType bad = goodTower().withCost(0).withParam("range", -1).withParam("cooldown", 0.01);
    const auto d = StructureTypeValidator().validate(bad, ctx);
    CHECK(hasCode(d, "outOfRange", "structures.arrow_tower.cost"));
    CHECK(hasCode(d, "outOfRange", "structures.arrow_tower.params.range"));
    CHECK(hasCode(d, "outOfRange", "structures.arrow_tower.params.cooldown"));
}

TEST_CASE("StructureTypeValidator reports a missing parameter", "[validation]") {
    const GameProject p = goodProject();
    const ValidationContext ctx(p, knownMechanics());
    const StructureType noDamage(sid("t"), "tower", 10, "physical", mech("hitscan_fire"),
                                 mech("single_target_damage"), {{"range", 2}, {"cooldown", 1}});
    CHECK(hasCode(StructureTypeValidator().validate(noDamage, ctx), "missingParam", "structures.t.params.damage"));
}

TEST_CASE("StructureTypeValidator requires projectileSpeed for projectile towers", "[validation]") {
    const GameProject p = goodProject();
    const ValidationContext ctx(p, {mech("hitscan_fire"), mech("projectile_fire"), mech("single_target_damage")});
    const StructureType noSpeed(sid("cannon"), "tower", 10, "physical", mech("projectile_fire"),
                                mech("single_target_damage"), {{"damage", 5}, {"range", 2}, {"cooldown", 1}});
    CHECK(hasCode(StructureTypeValidator().validate(noSpeed, ctx), "missingParam",
                  "structures.cannon.params.projectileSpeed"));
    CHECK(hasCode(StructureTypeValidator().validate(noSpeed.withParam("projectileSpeed", 0), ctx), "outOfRange",
                  "structures.cannon.params.projectileSpeed"));
    CHECK(StructureTypeValidator().validate(noSpeed.withParam("projectileSpeed", 8), ctx).empty());
    CHECK(StructureTypeValidator().validate(goodTower(), ctx).empty());
}

TEST_CASE("EnemyTypeValidator checks health, speed and resistances", "[validation]") {
    const GameProject p = goodProject();
    const ValidationContext ctx(p, knownMechanics());
    const EnemyType bad(eid("ghost"), 0, -1, -5, {{"fire", 1.5}});
    const auto d = EnemyTypeValidator().validate(bad, ctx);
    CHECK(hasCode(d, "outOfRange", "enemies.ghost.maxHealth"));
    CHECK(hasCode(d, "outOfRange", "enemies.ghost.speed"));
    CHECK(hasCode(d, "outOfRange", "enemies.ghost.reward"));
    CHECK(hasCode(d, "outOfRange", "enemies.ghost.resistances.fire"));
}

TEST_CASE("EnemyTypeValidator checks the dodge skill", "[validation]") {
    const GameProject p = goodProject();
    const ValidationContext ctx(p, knownMechanics());

    const EnemyType bad(eid("ghost"), 10, 1, 1, {}, DodgeSkill{0, 0.5, -1});
    const auto d = EnemyTypeValidator().validate(bad, ctx);
    CHECK(hasCode(d, "outOfRange", "enemies.ghost.dodge.reaction"));
    CHECK(hasCode(d, "outOfRange", "enemies.ghost.dodge.distance"));
    CHECK(hasCode(d, "outOfRange", "enemies.ghost.dodge.cooldown"));

    const EnemyType zeroDistance(eid("ghost"), 10, 1, 1, {}, DodgeSkill{1, 0, 1});
    CHECK(hasCode(EnemyTypeValidator().validate(zeroDistance, ctx), "outOfRange", "enemies.ghost.dodge.distance"));

    const double nan = std::numeric_limits<double>::quiet_NaN();
    const EnemyType notANumber(eid("ghost"), 10, 1, 1, {}, DodgeSkill{nan, nan, nan});
    const auto n = EnemyTypeValidator().validate(notANumber, ctx);
    CHECK(hasCode(n, "outOfRange", "enemies.ghost.dodge.reaction"));
    CHECK(hasCode(n, "outOfRange", "enemies.ghost.dodge.distance"));
    CHECK(hasCode(n, "outOfRange", "enemies.ghost.dodge.cooldown"));

    const EnemyType good(eid("ghost"), 10, 1, 1, {}, DodgeSkill{1.2, 0.45, 1.0});
    CHECK(EnemyTypeValidator().validate(good, ctx).empty());
}

TEST_CASE("LevelValidator checks the road", "[validation]") {
    const GameProject p = goodProject();
    const ValidationContext ctx(p, knownMechanics());
    LevelDefinition l = goodLevel();
    l.road = {HexCoord(0, 0), HexCoord(2, 0), HexCoord(2, 0), HexCoord(9, 9)};
    const auto d = LevelValidator().validate(l, ctx);
    CHECK(hasCode(d, "notAdjacent", "levels.level_1.road[1]"));
    CHECK(hasCode(d, "duplicateCell", "levels.level_1.road[2]"));
    CHECK(hasCode(d, "outsideMap", "levels.level_1.road[3]"));
}

TEST_CASE("LevelValidator rejects a short road and a bad map size", "[validation]") {
    const GameProject p = goodProject();
    const ValidationContext ctx(p, knownMechanics());
    LevelDefinition l = goodLevel();
    l.width = 2;
    l.road = {HexCoord(0, 0)};
    const auto d = LevelValidator().validate(l, ctx);
    CHECK(hasCode(d, "outOfRange", "levels.level_1.size"));
    CHECK(hasCode(d, "roadTooShort"));
}

TEST_CASE("LevelValidator checks waves against the project", "[validation]") {
    const GameProject p = goodProject();
    const ValidationContext ctx(p, knownMechanics());
    LevelDefinition l = goodLevel();
    l.waves.clear();
    l.waves.emplace_back(0.0, eid("dragon"), 0, 0.001);
    const auto d = LevelValidator().validate(l, ctx);
    CHECK(hasCode(d, "unknownEnemy", "levels.level_1.waves[0].enemy"));
    CHECK(hasCode(d, "outOfRange", "levels.level_1.waves[0].count"));
    CHECK(hasCode(d, "outOfRange", "levels.level_1.waves[0].interval"));
}

TEST_CASE("LevelValidator needs at least one wave, lives and non-negative coins", "[validation]") {
    const GameProject p = goodProject();
    const ValidationContext ctx(p, knownMechanics());
    LevelDefinition l = goodLevel();
    l.waves.clear();
    l.lives = 0;
    l.startCoins = -1;
    const auto d = LevelValidator().validate(l, ctx);
    CHECK(hasCode(d, "noWaves"));
    CHECK(hasCode(d, "outOfRange", "levels.level_1.lives"));
    CHECK(hasCode(d, "outOfRange", "levels.level_1.startCoins"));
}

TEST_CASE("ProjectValidator collects problems from every part", "[validation]") {
    GameProject p("bad");
    p.addStructure(goodTower().withCost(0));
    p.addEnemy(EnemyType(eid("grunt"), 0, 1, 1));
    const ValidationContext ctx(p, knownMechanics());
    const auto d = ProjectValidator().validate(p, ctx);
    CHECK(d.hasErrors());
    CHECK(hasCode(d, "outOfRange", "structures.arrow_tower.cost"));
    CHECK(hasCode(d, "outOfRange", "enemies.grunt.maxHealth"));
    CHECK(hasCode(d, "empty", "levels"));
}

TEST_CASE("Wide roads may list side cells out of traversal order", "[validation]") {
    const GameProject p = goodProject();
    const ValidationContext ctx(p, knownMechanics());
    LevelDefinition l = goodLevel();
    l.road = {{0, 0}, {2, 1}, {1, 1}, {1, 0}, {2, 0}};
    CHECK_FALSE(hasCode(LevelValidator().validate(l, ctx), "notAdjacent"));
    l.road.insert(l.road.begin() + 1, HexCoord(4, 0));
    CHECK(hasCode(LevelValidator().validate(l, ctx), "notAdjacent"));
}
