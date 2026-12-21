#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <map>
#include <optional>

#include "td/commands/BuildCommand.h"
#include "td/engine/Phases.h"
#include "td/engine/SimulationEngine.h"

using namespace td::engine;
using namespace td::defs;
using td::commands::BuildCommand;
using td::core::HexCoord;
using td::core::MechanicId;
using td::mechanics::MechanicRegistry;
using td::state::Enemy;
using td::state::GameState;
using td::state::Outcome;
using td::state::Projectile;

namespace {

MechanicId mech(const char* s) { return MechanicId::tryParse(s).value(); }
StructureId sid(const char* s) { return StructureId::tryParse(s).value(); }
EnemyId eid(const char* s) { return EnemyId::tryParse(s).value(); }
LevelId lid(const char* s) { return LevelId::tryParse(s).value(); }

struct Setup {
    double enemyHealth = 30;
    double enemySpeed = 2;
    double resistance = 0;
    double towerRange = 3;
    double towerCooldown = 0.5;
    int startCoins = 100;
    int lives = 2;
    int count = 3;
    std::string damageMechanic = "single_target_damage";
    std::string fireMechanic = "hitscan_fire";
    double projectileSpeed = 8;
    std::optional<DodgeSkill> dodge;
};

GameProject makeProject(const Setup& s = {}) {
    GameProject p("test");
    std::map<std::string, td::core::Scalar> params{
        {"damage", 10}, {"range", s.towerRange}, {"cooldown", s.towerCooldown}};
    if (s.fireMechanic == "projectile_fire") params["projectileSpeed"] = s.projectileSpeed;
    p.addStructure(StructureType(sid("arrow_tower"), "tower", 50, "physical", mech(s.fireMechanic.c_str()),
                                 mech(s.damageMechanic.c_str()), params));
    p.addEnemy(EnemyType(eid("grunt"), s.enemyHealth, s.enemySpeed, 5, {{"physical", s.resistance}}, s.dodge));
    LevelDefinition l(lid("level_1"), "First");
    l.width = 6;
    l.height = 3;
    for (int q = 0; q < 6; ++q) l.road.emplace_back(q, 0);
    l.startCoins = s.startCoins;
    l.lives = s.lives;
    l.waves.emplace_back(0.0, eid("grunt"), s.count, 1.0);
    p.addLevel(l);
    return p;
}

std::shared_ptr<SimulationEngine> makeEngine(const Setup& s = {}) {
    const auto r = SimulationEngine::create(makeProject(s), lid("level_1"), MechanicRegistry::withBuiltIns());
    REQUIRE(r.isOk());
    return r.value();
}

void build(SimulationEngine& e, int q, int r) {
    e.submit(std::make_shared<BuildCommand>(sid("arrow_tower"), HexCoord(q, r)));
}

Setup archers() {
    Setup s;
    s.fireMechanic = "projectile_fire";
    return s;
}

bool hasProjectile(const GameState& state, int id) {
    for (const Projectile& p : state.projectiles())
        if (p.id() == id) return true;
    return false;
}

const Enemy* findEnemy(const GameState& state, int id) {
    for (const Enemy& e : state.enemies())
        if (e.id() == id) return &e;
    return nullptr;
}

int runUntilFinished(SimulationEngine& e, int limit = 5000) {
    int steps = 0;
    while (!e.isFinished() && steps < limit) {
        e.step();
        ++steps;
    }
    return steps;
}
}

TEST_CASE("the engine starts a level from the project", "[engine]") {
    const auto e = makeEngine();
    CHECK(e->getState().getTick().value() == 0);
    CHECK(e->getState().coins() == 100);
    CHECK(e->getState().lives() == 2);
    CHECK(e->getState().outcome() == Outcome::Running);
    CHECK(e->config().route().size() == 6);
}

TEST_CASE("create fails with a clear reason", "[engine]") {
    const MechanicRegistry mechanics = MechanicRegistry::withBuiltIns();
    const GameProject ok = makeProject();

    const auto noLevel = SimulationEngine::create(ok, lid("level_9"), mechanics);
    REQUIRE_FALSE(noLevel.isOk());
    CHECK(noLevel.error().code() == "unknownId");

    const auto badStep = SimulationEngine::create(ok, lid("level_1"), mechanics, 0);
    CHECK_FALSE(badStep.isOk());

    GameProject invalid = makeProject();
    invalid.replaceStructure(invalid.findStructure(sid("arrow_tower")).value().withCost(0));
    const auto bad = SimulationEngine::create(invalid, lid("level_1"), mechanics);
    REQUIRE_FALSE(bad.isOk());
    CHECK(bad.error().fieldPath() == "structures.arrow_tower.cost");

    Setup unknown;
    unknown.damageMechanic = "laser";
    CHECK(SimulationEngine::create(makeProject(unknown), lid("level_1"), mechanics).error().code() ==
          "unknownMechanic");

    Setup wrongKind;
    wrongKind.damageMechanic = "hitscan_fire";
    const auto wk = SimulationEngine::create(makeProject(wrongKind), lid("level_1"), mechanics);
    REQUIRE_FALSE(wk.isOk());
    CHECK(wk.error().code() == "wrongMechanicKind");
}

TEST_CASE("create fails when the road has a gap", "[engine]") {
    GameProject p = makeProject();
    LevelDefinition l = p.findLevel(lid("level_1")).value();
    l.road = {HexCoord(0, 0), HexCoord(1, 0), HexCoord(3, 0)};
    GameProject broken("broken");
    broken.addStructure(p.findStructure(sid("arrow_tower")).value());
    broken.addEnemy(p.findEnemy(eid("grunt")).value());
    broken.addLevel(l);
    const auto r = SimulationEngine::create(broken, lid("level_1"), MechanicRegistry::withBuiltIns());
    REQUIRE_FALSE(r.isOk());
    CHECK(r.error().code() == "notAdjacent");
}

TEST_CASE("enemies appear on schedule", "[engine]") {
    const auto e = makeEngine();
    e->step();
    CHECK(e->getState().enemies().size() == 1);
    for (int i = 0; i < 19; ++i) e->step();
    CHECK(e->getState().enemies().size() == 1);
    e->step();
    CHECK(e->getState().enemies().size() == 2);
    CHECK(e->getState().enemies()[0].progress() > e->getState().enemies()[1].progress());
}

TEST_CASE("without towers the enemies reach the goal and the level is lost", "[engine]") {
    const auto e = makeEngine();
    const int steps = runUntilFinished(*e);
    CHECK(e->getState().outcome() == Outcome::Lost);
    CHECK(e->getState().lives() == 0);
    CHECK(steps > 50);
    CHECK(steps < 200);
}

TEST_CASE("a tower kills the enemies and the player wins, earning the rewards", "[engine]") {
    const auto e = makeEngine();
    build(*e, 2, 1);
    runUntilFinished(*e);
    CHECK(e->getState().outcome() == Outcome::Won);
    CHECK(e->getState().lives() == 2);
    CHECK(e->getState().coins() == 100 - 50 + 3 * 5);
    CHECK(e->getState().enemies().empty());
}

TEST_CASE("a tower shoots, then waits for its cooldown", "[engine]") {
    Setup s;
    s.enemyHealth = 1000;
    s.enemySpeed = 0.1;
    const auto e = makeEngine(s);
    build(*e, 2, 1);
    e->step();
    CHECK(e->getState().enemies()[0].health() == 990);
    for (int i = 0; i < 9; ++i) e->step();
    CHECK(e->getState().enemies()[0].health() == 990);
    e->step();
    CHECK(e->getState().enemies()[0].health() == 980);
}

TEST_CASE("a tower does not shoot at an enemy out of range", "[engine]") {
    Setup s;
    s.enemyHealth = 1000;
    s.enemySpeed = 0.1;
    s.towerRange = 0.5;
    const auto e = makeEngine(s);
    build(*e, 5, 2);
    for (int i = 0; i < 30; ++i) e->step();
    CHECK(e->getState().enemies()[0].health() == 1000);
}

TEST_CASE("resistance makes the tower weaker", "[engine]") {
    Setup s;
    s.enemyHealth = 1000;
    s.enemySpeed = 0.1;
    s.resistance = 0.5;
    const auto e = makeEngine(s);
    build(*e, 2, 1);
    e->step();
    CHECK(e->getState().enemies()[0].health() == 995);
}

TEST_CASE("a rejected command is reported and does not break the step", "[engine]") {
    Setup s;
    s.startCoins = 10;
    const auto e = makeEngine(s);
    build(*e, 2, 1);
    e->step();
    REQUIRE(e->lastRejections().size() == 1);
    CHECK((*e->lastRejections().begin()).code() == "notEnoughCoins");
    CHECK(e->getState().structures().empty());
    CHECK(e->getState().getTick().value() == 1);
    e->step();
    CHECK(e->lastRejections().empty());
}

TEST_CASE("nothing happens after the level is over", "[engine]") {
    const auto e = makeEngine();
    runUntilFinished(*e);
    const auto hash = e->getState().hash();
    const auto tick = e->getState().getTick().value();
    build(*e, 2, 1);
    e->step();
    CHECK(e->getState().getTick().value() == tick);
    CHECK(e->getState().hash() == hash);
}

TEST_CASE("the same commands give exactly the same game", "[engine]") {
    auto play = [](int buildTick) {
        const auto e = makeEngine();
        std::vector<std::uint64_t> hashes;
        for (int i = 0; i < 300 && !e->isFinished(); ++i) {
            if (i == buildTick) build(*e, 2, 1);
            e->step();
            hashes.push_back(e->getState().hash());
        }
        return hashes;
    };
    CHECK(play(5) == play(5));
    CHECK(play(5) != play(6));
}

TEST_CASE("a projectile flies before it hits", "[engine]") {
    Setup s = archers();
    s.enemyHealth = 1000;
    const auto e = makeEngine(s);
    build(*e, 2, 1);
    e->step();
    CHECK(e->getState().enemies()[0].health() == 1000);
    REQUIRE(e->getState().projectiles().size() == 1);
    CHECK(e->getState().structures()[0].facing() != 0);
    const int shot = e->getState().projectiles()[0].id();
    for (int i = 0; i < 30 && hasProjectile(e->getState(), shot); ++i) e->step();
    CHECK_FALSE(hasProjectile(e->getState(), shot));
    CHECK(e->getState().enemies()[0].health() == 990);
}

TEST_CASE("an enemy without dodge is always hit", "[engine]") {
    Setup s = archers();
    s.enemyHealth = 1000;
    const auto e = makeEngine(s);
    build(*e, 2, 1);
    std::map<int, int> targets;
    int shots = 0;
    int hits = 0;
    for (int i = 0; i < 200 && !e->isFinished(); ++i) {
        const GameState before = e->getState().clone();
        e->step();
        const GameState& after = e->getState();
        for (const Projectile& p : after.projectiles())
            if (targets.emplace(p.id(), p.targetId()).second) ++shots;
        for (const Projectile& p : before.projectiles()) {
            if (hasProjectile(after, p.id())) continue;
            const Enemy* was = findEnemy(before, p.targetId());
            const Enemy* now = findEnemy(after, p.targetId());
            if (now == nullptr) continue;
            CHECK(now->health() < was->health());
            ++hits;
        }
    }
    CHECK(shots > 5);
    CHECK(hits > 5);
}

TEST_CASE("a dodging enemy makes the projectile miss", "[engine]") {
    Setup s = archers();
    s.enemyHealth = 1000;
    s.dodge = DodgeSkill{1.5, 0.4, 2.0};
    const auto e = makeEngine(s);
    build(*e, 2, 1);
    e->step();
    REQUIRE(e->getState().projectiles().size() == 1);
    const int shot = e->getState().projectiles()[0].id();
    const int target = e->getState().projectiles()[0].targetId();
    bool stepped = false;
    for (int i = 0; i < 40 && hasProjectile(e->getState(), shot); ++i) {
        e->step();
        const Enemy* enemy = findEnemy(e->getState(), target);
        REQUIRE(enemy != nullptr);
        if (enemy->sideOffset() != 0) stepped = true;
    }
    CHECK_FALSE(hasProjectile(e->getState(), shot));
    CHECK(stepped);
    CHECK(findEnemy(e->getState(), target)->health() == 1000);
}

TEST_CASE("after a dodge the enemy is open until the cooldown ends", "[engine]") {
    Setup s = archers();
    s.enemyHealth = 1000;
    s.dodge = DodgeSkill{1.5, 0.4, 5.0};
    const auto e = makeEngine(s);
    build(*e, 2, 1);
    e->step();
    REQUIRE(e->getState().projectiles().size() == 1);
    const int shot = e->getState().projectiles()[0].id();
    const int target = e->getState().projectiles()[0].targetId();
    bool missed = false;
    bool hit = false;
    int dodges = 0;
    int cooldown = 0;
    for (int i = 0; i < 100 && !e->isFinished(); ++i) {
        e->step();
        const Enemy* enemy = findEnemy(e->getState(), target);
        if (enemy == nullptr) break;
        if (enemy->dodgeCooldown() > cooldown) ++dodges;
        cooldown = enemy->dodgeCooldown();
        if (!missed && !hasProjectile(e->getState(), shot) && enemy->health() == 1000) missed = true;
        if (enemy->health() < 1000) hit = true;
    }
    CHECK(missed);
    CHECK(hit);
    CHECK(dodges == 1);
}

TEST_CASE("the sniper bullet cannot be dodged", "[engine]") {
    Setup s = archers();
    s.enemyHealth = 1000;
    s.projectileSpeed = 30;
    s.dodge = DodgeSkill{1.5, 0.4, 0.5};
    const auto e = makeEngine(s);
    build(*e, 2, 1);
    e->step();
    REQUIRE(e->getState().projectiles().size() == 1);
    const int shot = e->getState().projectiles()[0].id();
    const int target = e->getState().projectiles()[0].targetId();
    for (int i = 0; i < 20 && hasProjectile(e->getState(), shot); ++i) e->step();
    CHECK_FALSE(hasProjectile(e->getState(), shot));
    CHECK(findEnemy(e->getState(), target)->health() == 990);
}

TEST_CASE("two runs with the same commands give the same hash", "[engine]") {
    Setup s = archers();
    s.dodge = DodgeSkill{1.5, 0.4, 1.0};
    auto play = [&s]() {
        const auto e = makeEngine(s);
        for (int i = 0; i < 300 && !e->isFinished(); ++i) {
            if (i == 3) build(*e, 2, 1);
            if (i == 40) build(*e, 4, 1);
            e->step();
        }
        return e->getState().hash();
    };
    CHECK(play() == play());
}

TEST_CASE("a projectile whose target died flies on and expires", "[engine]") {
    Setup s = archers();
    s.enemyHealth = 10;
    s.count = 2;
    s.enemySpeed = 0.5;
    const auto e = makeEngine(s);
    build(*e, 1, 1);
    build(*e, 2, 1);
    e->step();
    REQUIRE(e->getState().projectiles().size() == 2);
    const int first = e->getState().enemies()[0].id();
    for (int i = 0; i < 30 && findEnemy(e->getState(), first) != nullptr; ++i) e->step();
    REQUIRE(findEnemy(e->getState(), first) == nullptr);
    CHECK(e->getState().coins() == 100 - 100 + 5);
    CHECK(e->getState().projectiles().size() == 1);
    for (int i = 0; i < 30 && !e->getState().projectiles().empty(); ++i) e->step();
    CHECK(e->getState().projectiles().empty());
    CHECK(e->getState().coins() == 100 - 100 + 5);
}

TEST_CASE("two lethal hits in one tick pay the reward once", "[engine]") {
    Setup s = archers();
    s.enemyHealth = 10;
    const auto config = EngineConfig::create(makeProject(s), lid("level_1"), MechanicRegistry::withBuiltIns(), 0.05);
    REQUIRE(config.isOk());
    GameState state(lid("level_1"), 0, 2, 1);
    state.enemies().emplace_back(state.allocateEntityId(), eid("grunt"), 10, config.value()->route());
    const int enemy = state.enemies()[0].id();
    const td::core::Vec2 at = state.enemies()[0].position();
    state.projectiles().emplace_back(state.allocateEntityId(), 0, enemy, sid("arrow_tower"),
                                     at + td::core::Vec2(-0.2, 0), td::core::Vec2(0.4, 0), 5);
    state.projectiles().emplace_back(state.allocateEntityId(), 0, enemy, sid("arrow_tower"),
                                     at + td::core::Vec2(0.2, 0), td::core::Vec2(-0.4, 0), 5);
    ProjectilePhase(config.value()).execute(state);
    DeathPhase(config.value()).execute(state);
    CHECK(state.coins() == 5);
    CHECK(state.enemies().empty());
    CHECK(state.projectiles().size() == 1);
}

TEST_CASE("the engine config turns projectile speed and dodge into ticks", "[engine]") {
    Setup s = archers();
    s.dodge = DodgeSkill{1.2, 0.4, 1.0};
    const MechanicRegistry mechanics = MechanicRegistry::withBuiltIns();
    const auto archer = EngineConfig::create(makeProject(s), lid("level_1"), mechanics, 0.05);
    REQUIRE(archer.isOk());
    CHECK(archer.value()->towerStats(sid("arrow_tower"))->projectileSpeed == Catch::Approx(0.4));
    const DodgeStats* dodge = archer.value()->dodgeStats(eid("grunt"));
    REQUIRE(dodge != nullptr);
    CHECK(dodge->reaction == Catch::Approx(1.2));
    CHECK(dodge->sidestep == Catch::Approx(0.4));
    CHECK(dodge->cooldownTicks == 20);

    const auto plain = EngineConfig::create(makeProject(), lid("level_1"), mechanics, 0.05);
    REQUIRE(plain.isOk());
    CHECK(plain.value()->towerStats(sid("arrow_tower"))->projectileSpeed == 0);
    CHECK(plain.value()->dodgeStats(eid("grunt")) == nullptr);
}

namespace {

struct Defence {
    std::map<std::string, td::core::Scalar> tower{{"damage", 10}, {"range", 3}, {"cooldown", 0.5}};
    std::map<std::string, td::core::Scalar> barricade{{"hp", 20}};
    std::map<std::string, td::core::Scalar> spawner{
        {"hp", 30}, {"unitHp", 30}, {"unitDamage", 10}, {"unitCount", 2}, {"spawnInterval", 1}};
    std::vector<PlacedDefinition> placed;
    int count = 1;
    double interval = 1;
    double speed = 2;
    int lives = 3;
};

std::shared_ptr<SimulationEngine> makeDefence(const Defence& d) {
    GameProject p("defence");
    const auto fire = mech("hitscan_fire");
    const auto damage = mech("single_target_damage");
    p.addStructure(StructureType(sid("arrow_tower"), "tower", 50, "physical", fire, damage, d.tower));
    p.addStructure(StructureType(sid("wall"), "barricade", 10, "physical", fire, damage, d.barricade));
    p.addStructure(StructureType(sid("camp"), "spawner", 10, "physical", fire, damage, d.spawner));
    p.addEnemy(EnemyType(eid("grunt"), 30, d.speed, 5, {}, std::nullopt, 10));
    LevelDefinition l(lid("level_1"), "First");
    l.width = 6;
    l.height = 3;
    for (int q = 0; q < 6; ++q) l.road.emplace_back(q, 0);
    l.startCoins = 100;
    l.lives = d.lives;
    l.waves.emplace_back(0.0, eid("grunt"), d.count, d.interval);
    l.placed = d.placed;
    p.addLevel(l);
    const auto r = SimulationEngine::create(p, lid("level_1"), MechanicRegistry::withBuiltIns());
    REQUIRE(r.isOk());
    return r.value();
}

void steps(SimulationEngine& e, int n) {
    for (int i = 0; i < n; ++i) e.step();
}
}

TEST_CASE("splash damage hurts enemies around the target", "[defence]") {
    Defence d;
    d.count = 2;
    d.interval = 0.05;
    d.placed = {{sid("arrow_tower"), HexCoord(0, 1)}};
    auto single = makeDefence(d);
    steps(*single, 12);
    d.tower["splashRadius"] = 1;
    auto splash = makeDefence(d);
    steps(*splash, 12);

    double singleTotal = 0, splashTotal = 0;
    for (const Enemy& e : single->getState().enemies()) singleTotal += e.health();
    for (const Enemy& e : splash->getState().enemies()) splashTotal += e.health();
    CHECK(splashTotal < singleTotal);
}

TEST_CASE("barricade stops enemies until they break it", "[defence]") {
    Defence d;
    d.placed = {{sid("wall"), HexCoord(3, 0)}};
    auto e = makeDefence(d);
    steps(*e, 35);
    REQUIRE(e->getState().enemies().size() == 1);
    CHECK(e->getState().enemies()[0].progress() == Catch::Approx(2.6));
    steps(*e, 100);
    CHECK(e->getState().structures().empty());
    CHECK(e->getState().lives() == 2);
}

TEST_CASE("barricade can bring a unit that fights in front of it", "[defence]") {
    Defence d;
    d.barricade = {{"hp", 20}, {"unitHp", 100}, {"unitDamage", 20}};
    d.placed = {{sid("wall"), HexCoord(3, 0)}};
    auto e = makeDefence(d);
    CHECK(e->getState().units().size() == 1);
    steps(*e, 120);
    CHECK(e->getState().outcome() == Outcome::Won);
    CHECK(e->getState().coins() == 105);
    CHECK(e->getState().structures().size() == 1);
}

TEST_CASE("spawner releases units up to a limit and they kill enemies", "[defence]") {
    Defence d;
    d.placed = {{sid("camp"), HexCoord(3, 1)}};
    auto e = makeDefence(d);
    steps(*e, 25);
    CHECK(e->getState().units().size() == 4);
    steps(*e, 100);
    CHECK(e->getState().outcome() == Outcome::Won);
}

TEST_CASE("barricades only go on the inner part of the path", "[defence]") {
    Defence d;
    auto e = makeDefence(d);
    e->submit(std::make_shared<BuildCommand>(sid("wall"), HexCoord(0, 0)));
    e->submit(std::make_shared<BuildCommand>(sid("wall"), HexCoord(2, 1)));
    e->submit(std::make_shared<BuildCommand>(sid("wall"), HexCoord(2, 0)));
    e->step();
    CHECK(e->lastRejections().errors().size() == 2);
    CHECK(e->getState().structures().size() == 1);
    CHECK(e->getState().coins() == 90);
}
