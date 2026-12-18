#include <catch2/catch_test_macros.hpp>

#include "td/api/EngineApi.h"
#include "td/commands/BuildCommand.h"

using namespace td::api;
using namespace td::defs;
using td::commands::BuildCommand;
using td::core::HexCoord;
using td::core::MechanicId;
using td::mechanics::MechanicRegistry;

namespace {

MechanicId mech(const char* s) { return MechanicId::tryParse(s).value(); }
StructureId sid(const char* s) { return StructureId::tryParse(s).value(); }
EnemyId eid(const char* s) { return EnemyId::tryParse(s).value(); }
LevelId lid(const char* s) { return LevelId::tryParse(s).value(); }

GameProject project() {
    GameProject p("test");
    p.addStructure(StructureType(sid("arrow_tower"), "tower", 50, "physical", mech("hitscan_fire"),
                                 mech("single_target_damage"),
                                 {{"damage", 10}, {"range", 3}, {"cooldown", 0.5}}));
    p.addEnemy(EnemyType(eid("grunt"), 30, 2, 5));
    for (const char* id : {"level_1", "level_2"}) {
        LevelDefinition l(lid(id), id);
        l.width = 6;
        l.height = 3;
        for (int q = 0; q < 6; ++q) l.road.emplace_back(q, 0);
        l.startCoins = 100;
        l.lives = 2;
        l.waves.emplace_back(0.0, eid("grunt"), 3, 1.0);
        p.addLevel(l);
    }
    return p;
}

}

TEST_CASE("before startLevel there is nothing to read", "[engine-api]") {
    EngineApi api(project(), MechanicRegistry::withBuiltIns());
    CHECK_FALSE(api.hasLevel());
    CHECK(api.getSnapshot().error().code() == "noLevel");
    api.advance(1);
    api.submitCommand(std::make_shared<BuildCommand>(sid("arrow_tower"), HexCoord(2, 1)));
    CHECK(api.takeRejections().empty());
}

TEST_CASE("startLevel follows the campaign rules", "[engine-api]") {
    EngineApi api(project(), MechanicRegistry::withBuiltIns());
    CHECK(api.startLevel("level_2").error().code() == "locked");
    CHECK(api.startLevel("level_9").error().code() == "unknownId");
    REQUIRE(api.startLevel("level_1").isOk());
    CHECK(api.hasLevel());
}

TEST_CASE("a won level is reported to the campaign exactly once", "[engine-api]") {
    EngineApi api(project(), MechanicRegistry::withBuiltIns());
    REQUIRE(api.startLevel("level_1").isOk());
    api.submitCommand(std::make_shared<BuildCommand>(sid("arrow_tower"), HexCoord(2, 1)));
    api.advance(30);
    REQUIRE(api.getSnapshot().value().outcome() == td::state::Outcome::Won);
    CHECK(api.campaign().progress().isCompleted("level_1"));
    api.advance(5);
    CHECK(api.campaign().progress().completedCount() == 1);
    REQUIRE(api.startLevel("level_2").isOk());
}

TEST_CASE("a lost level does not open the next one", "[engine-api]") {
    EngineApi api(project(), MechanicRegistry::withBuiltIns());
    REQUIRE(api.startLevel("level_1").isOk());
    api.advance(30);
    CHECK(api.getSnapshot().value().outcome() == td::state::Outcome::Lost);
    CHECK(api.campaign().progress().completedCount() == 0);
}

TEST_CASE("rejected commands can be read once", "[engine-api]") {
    EngineApi api(project(), MechanicRegistry::withBuiltIns());
    REQUIRE(api.startLevel("level_1").isOk());
    api.submitCommand(std::make_shared<BuildCommand>(sid("arrow_tower"), HexCoord(1, 0)));
    api.advance(0.1);
    const auto rejected = api.takeRejections();
    REQUIRE(rejected.size() == 1);
    CHECK(rejected[0].code() == "onRoad");
    CHECK(api.takeRejections().empty());
}
