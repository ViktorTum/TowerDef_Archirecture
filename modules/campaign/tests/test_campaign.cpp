#include <catch2/catch_test_macros.hpp>

#include "td/campaign/CampaignService.h"
#include "td/commands/BuildCommand.h"

using namespace td::campaign;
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

LevelDefinition level(const char* id, int lives) {
    LevelDefinition l(lid(id), id);
    l.width = 6;
    l.height = 3;
    for (int q = 0; q < 6; ++q) l.road.emplace_back(q, 0);
    l.startCoins = 100;
    l.lives = lives;
    l.waves.emplace_back(0.0, eid("grunt"), 2, 1.0);
    return l;
}

GameProject project() {
    GameProject p("test");
    p.addStructure(StructureType(sid("arrow_tower"), "tower", 50, "physical", mech("hitscan_fire"),
                                 mech("single_target_damage"),
                                 {{"damage", 10}, {"range", 3}, {"cooldown", 0.5}}));
    p.addEnemy(EnemyType(eid("grunt"), 30, 2, 5));
    p.addLevel(level("level_1", 2));
    p.addLevel(level("level_2", 3));
    return p;
}

CampaignService service() { return CampaignService(project(), MechanicRegistry::withBuiltIns()); }

}

TEST_CASE("CampaignProgress remembers completed levels", "[campaign]") {
    CampaignProgress p;
    CHECK_FALSE(p.isCompleted("level_1"));
    p.markCompleted("level_1");
    p.markCompleted("level_1");
    CHECK(p.isCompleted("level_1"));
    CHECK(p.completedCount() == 1);
}

TEST_CASE("only the first level is open at the start", "[campaign]") {
    const CampaignService c = service();
    REQUIRE(c.nodes() == std::vector<std::string>{"level_1", "level_2"});
    CHECK(c.isUnlocked("level_1"));
    CHECK_FALSE(c.isUnlocked("level_2"));
    CHECK_FALSE(c.isUnlocked("level_9"));
}

TEST_CASE("launching a locked or unknown level fails", "[campaign]") {
    const CampaignService c = service();
    CHECK(c.launch("level_2").error().code() == "locked");
    CHECK(c.launch("level_9").error().code() == "unknownId");
    CHECK(c.launch("Level 1!").error().code() == "invalidId");
}

TEST_CASE("winning a level opens the next one", "[campaign]") {
    CampaignService c = service();
    const auto launched = c.launch("level_1");
    REQUIRE(launched.isOk());
    const auto session = launched.value();
    session->submit(std::make_shared<BuildCommand>(sid("arrow_tower"), HexCoord(2, 1)));
    session->advance(60);
    REQUIRE(session->isFinished());
    CHECK(session->getResult() == "won");

    c.onLevelFinished(session->nodeId(), session->getResult());
    CHECK(c.progress().isCompleted("level_1"));
    CHECK(c.isUnlocked("level_2"));
    CHECK(c.launch("level_2").isOk());
}

TEST_CASE("a lost level does not open the next one", "[campaign]") {
    CampaignService c = service();
    const auto session = c.launch("level_1").value();
    session->advance(60);
    REQUIRE(session->isFinished());
    CHECK(session->getResult() == "lost");
    c.onLevelFinished(session->nodeId(), session->getResult());
    CHECK_FALSE(c.isUnlocked("level_2"));
    c.onLevelFinished("level_9", "won");
    CHECK(c.progress().completedCount() == 0);
}

TEST_CASE("advance turns real time into whole steps and keeps the remainder", "[campaign]") {
    CampaignService c = service();
    const auto session = c.launch("level_1").value();
    session->advance(0.02);
    CHECK(session->getState().getTick().value() == 0);
    session->advance(0.04);
    CHECK(session->getState().getTick().value() == 1);
    session->advance(0.04);
    CHECK(session->getState().getTick().value() == 2);
    session->advance(-1);
    session->advance(0);
    CHECK(session->getState().getTick().value() == 2);
}

TEST_CASE("one huge advance cannot freeze the game", "[campaign]") {
    CampaignService c = service();
    const auto session = c.launch("level_1").value();
    session->advance(1e6);
    CHECK(session->getState().getTick().value() <= LevelSession::kMaxStepsPerAdvance);
}

TEST_CASE("the session logs commands with the tick they were sent on", "[campaign]") {
    CampaignService c = service();
    const auto session = c.launch("level_1").value();
    session->advance(0.5);
    session->submit(std::make_shared<BuildCommand>(sid("arrow_tower"), HexCoord(2, 1)));
    session->submit(nullptr);
    REQUIRE(session->commandLog().size() == 1);
    CHECK(session->commandLog()[0].tick == 10);
    CHECK(session->commandLog()[0].command->type() == "build");
}

TEST_CASE("a session ignores time after the level is over", "[campaign]") {
    CampaignService c = service();
    const auto session = c.launch("level_1").value();
    session->advance(60);
    const auto tick = session->getState().getTick().value();
    session->advance(10);
    CHECK(session->getState().getTick().value() == tick);
}

TEST_CASE("rejected commands of all steps are collected until taken", "[campaign]") {
    CampaignService c = service();
    const auto session = c.launch("level_1").value();
    session->submit(std::make_shared<BuildCommand>(sid("arrow_tower"), HexCoord(1, 0)));
    session->advance(0.5);
    session->submit(std::make_shared<BuildCommand>(sid("arrow_tower"), HexCoord(9, 9)));
    session->advance(0.5);
    const auto rejected = session->takeRejections();
    REQUIRE(rejected.size() == 2);
    CHECK(rejected[0].code() == "onRoad");
    CHECK(rejected[1].code() == "outsideMap");
    CHECK(session->takeRejections().empty());
}
