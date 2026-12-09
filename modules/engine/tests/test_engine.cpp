#include <catch2/catch_test_macros.hpp>

#include "td/commands/BuildCommand.h"
#include "td/engine/SimulationEngine.h"

using namespace td::engine;
using namespace td::defs;
using td::commands::BuildCommand;
using td::core::HexCoord;
using td::core::MechanicId;
using td::mechanics::MechanicRegistry;
using td::state::Outcome;

namespace {

MechanicId mech(const char* s) { return MechanicId::tryParse(s).value(); }
StructureId sid(const char* s) { return StructureId::tryParse(s).value(); }
EnemyId eid(const char* s) { return EnemyId::tryParse(s).value(); }
LevelId lid(const char* s) { return LevelId::tryParse(s).value(); }

struct Setup {
    double enemyHealth = 30;
    double enemySpeed = 2;  // tiles per second: 0.1 tile per tick, the road of 6 cells takes ~50 ticks
    double resistance = 0;
    double towerRange = 3;
    double towerCooldown = 0.5;  // 10 ticks
    int startCoins = 100;
    int lives = 2;
    int count = 3;
    std::string damageMechanic = "single_target_damage";
};

GameProject makeProject(const Setup& s = {}) {
    GameProject p("test");
    p.addStructure(StructureType(sid("arrow_tower"), "tower", 50, "physical", mech("hitscan_fire"),
                                 mech(s.damageMechanic.c_str()),
                                 {{"damage", 10}, {"range", s.towerRange}, {"cooldown", s.towerCooldown}}));
    p.addEnemy(EnemyType(eid("grunt"), s.enemyHealth, s.enemySpeed, 5, {{"physical", s.resistance}}));
    LevelDefinition l(lid("level_1"), "First");
    l.width = 6;
    l.height = 3;
    for (int q = 0; q < 6; ++q) l.road.emplace_back(q, 0);
    l.startCoins = s.startCoins;
    l.lives = s.lives;
    l.waves.emplace_back(0.0, eid("grunt"), s.count, 1.0);  // one enemy per second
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

int runUntilFinished(SimulationEngine& e, int limit = 5000) {
    int steps = 0;
    while (!e.isFinished() && steps < limit) {
        e.step();
        ++steps;
    }
    return steps;
}

}  // namespace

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
    for (int i = 0; i < 19; ++i) e->step();       // 20 steps: the second enemy is due at tick 20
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
    for (int i = 0; i < 9; ++i) e->step();   // 10 steps in total
    CHECK(e->getState().enemies()[0].health() == 990);
    e->step();                               // the 11th step: the second shot
    CHECK(e->getState().enemies()[0].health() == 980);
}

TEST_CASE("a tower does not shoot at an enemy out of range", "[engine]") {
    Setup s;
    s.enemyHealth = 1000;
    s.enemySpeed = 0.1;
    s.towerRange = 0.5;
    const auto e = makeEngine(s);
    build(*e, 5, 2);                          // far from the first cell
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
