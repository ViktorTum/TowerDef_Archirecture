#include <catch2/catch_test_macros.hpp>

#include "td/commands/BuildCommand.h"
#include "td/commands/CommandProcessor.h"

using namespace td::commands;
using namespace td::defs;
using td::core::HexCoord;
using td::core::MechanicId;
using td::state::GameState;
using td::state::Outcome;

namespace {

MechanicId mech(const char* s) { return MechanicId::tryParse(s).value(); }
StructureId sid(const char* s) { return StructureId::tryParse(s).value(); }
EnemyId eid(const char* s) { return EnemyId::tryParse(s).value(); }
LevelId lid(const char* s) { return LevelId::tryParse(s).value(); }

GameProject project() {
    GameProject p("demo");
    p.addStructure(StructureType(sid("arrow_tower"), "tower", 50, "physical", mech("hitscan_fire"),
                                 mech("single_target_damage"),
                                 {{"damage", 10}, {"range", 2.5}, {"cooldown", 0.5}}));
    p.addEnemy(EnemyType(eid("grunt"), 30, 1.0, 5));
    LevelDefinition l(lid("level_1"), "First");
    l.width = 5;
    l.height = 3;
    l.road = {HexCoord(0, 0), HexCoord(1, 0), HexCoord(2, 0)};
    l.startCoins = 120;
    l.lives = 5;
    l.waves.emplace_back(0.0, eid("grunt"), 1, 1.0);
    p.addLevel(l);
    return p;
}

GameState freshState() { return GameState(lid("level_1"), 120, 5, 1); }

std::string codeOf(const td::core::Result<void>& r) { return r.isOk() ? "" : r.error().code(); }

}  // namespace

TEST_CASE("BuildCommand places a tower and takes the money", "[commands]") {
    const GameProject p = project();
    GameState s = freshState();
    const BuildCommand build(sid("arrow_tower"), HexCoord(2, 1));
    REQUIRE(build.execute(s, p).isOk());
    CHECK(s.coins() == 70);
    REQUIRE(s.structures().size() == 1);
    CHECK(s.structures()[0].cell() == HexCoord(2, 1));
    CHECK(s.structures()[0].typeId().str() == "arrow_tower");
    CHECK(build.type() == "build");
}

TEST_CASE("BuildCommand refuses the road, the sea and a taken cell", "[commands]") {
    const GameProject p = project();
    GameState s = freshState();
    CHECK(codeOf(BuildCommand(sid("arrow_tower"), HexCoord(1, 0)).execute(s, p)) == "onRoad");
    CHECK(codeOf(BuildCommand(sid("arrow_tower"), HexCoord(9, 9)).execute(s, p)) == "outsideMap");
    REQUIRE(BuildCommand(sid("arrow_tower"), HexCoord(2, 1)).execute(s, p).isOk());
    CHECK(codeOf(BuildCommand(sid("arrow_tower"), HexCoord(2, 1)).execute(s, p)) == "occupied");
    CHECK(s.coins() == 70);
    CHECK(s.structures().size() == 1);
}

TEST_CASE("BuildCommand refuses when there is not enough money", "[commands]") {
    const GameProject p = project();
    GameState s(lid("level_1"), 49, 5, 1);
    CHECK(codeOf(BuildCommand(sid("arrow_tower"), HexCoord(2, 1)).execute(s, p)) == "notEnoughCoins");
    CHECK(s.coins() == 49);
    CHECK(s.structures().empty());
}

TEST_CASE("BuildCommand refuses unknown ids and a finished level", "[commands]") {
    const GameProject p = project();
    GameState s = freshState();
    CHECK(codeOf(BuildCommand(sid("laser_tower"), HexCoord(2, 1)).execute(s, p)) == "unknownStructure");

    GameState other(lid("level_9"), 100, 5, 1);
    CHECK(codeOf(BuildCommand(sid("arrow_tower"), HexCoord(2, 1)).execute(other, p)) == "unknownLevel");

    s.setOutcome(Outcome::Lost);
    CHECK(codeOf(BuildCommand(sid("arrow_tower"), HexCoord(2, 1)).execute(s, p)) == "levelFinished");
}

TEST_CASE("CommandProcessor runs commands in the order they were sent", "[commands]") {
    const GameProject p = project();
    GameState s = freshState();
    CommandProcessor proc;
    proc.submit(std::make_shared<BuildCommand>(sid("arrow_tower"), HexCoord(2, 1)));
    proc.submit(std::make_shared<BuildCommand>(sid("arrow_tower"), HexCoord(3, 1)));
    proc.submit(std::make_shared<BuildCommand>(sid("arrow_tower"), HexCoord(4, 1)));  // no money left for the third
    CHECK(proc.pendingCount() == 3);

    const auto rejected = proc.processTick(s, p);
    CHECK(proc.pendingCount() == 0);
    CHECK(s.structures().size() == 2);
    REQUIRE(rejected.size() == 1);
    CHECK((*rejected.begin()).code() == "notEnoughCoins");
}

TEST_CASE("CommandProcessor ignores null and keeps going after a rejected command", "[commands]") {
    const GameProject p = project();
    GameState s = freshState();
    CommandProcessor proc;
    proc.submit(nullptr);
    proc.submit(std::make_shared<BuildCommand>(sid("arrow_tower"), HexCoord(1, 0)));  // road: rejected
    proc.submit(std::make_shared<BuildCommand>(sid("arrow_tower"), HexCoord(2, 1)));
    CHECK(proc.pendingCount() == 2);
    const auto rejected = proc.processTick(s, p);
    CHECK(rejected.size() == 1);
    CHECK(s.structures().size() == 1);
    CHECK(proc.processTick(s, p).empty());
}
