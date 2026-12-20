#include <catch2/catch_test_macros.hpp>

#include "td/campaign/CampaignService.h"
#include "td/commands/BuildCommand.h"
#include "td/replay/ReplayPlayer.h"
#include "td/replay/ReplayRecorder.h"

using namespace td::replay;
using namespace td::defs;
using td::campaign::CampaignService;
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
    LevelDefinition l(lid("level_1"), "First");
    l.width = 6;
    l.height = 3;
    for (int q = 0; q < 6; ++q) l.road.emplace_back(q, 0);
    l.startCoins = 150;
    l.lives = 2;
    l.waves.emplace_back(0.0, eid("grunt"), 3, 1.0);
    p.addLevel(l);
    return p;
}

std::shared_ptr<td::campaign::LevelSession> playGame(const CampaignService& c) {
    const auto session = c.launch("level_1").value();
    session->advance(0.5);
    session->submit(std::make_shared<BuildCommand>(sid("arrow_tower"), HexCoord(2, 1)));
    session->advance(1.0);
    session->submit(std::make_shared<BuildCommand>(sid("arrow_tower"), HexCoord(3, 1)));
    session->advance(60);
    return session;
}

}

TEST_CASE("a record is made from a played session", "[replay]") {
    const CampaignService c(project(), MechanicRegistry::withBuiltIns());
    const auto session = playGame(c);
    const ReplayRecord record = ReplayRecorder::fromSession(*session);

    CHECK(record.levelId().str() == "level_1");
    CHECK(record.commandCount() == 2);
    CHECK(record.commandsAt(10).size() == 1);
    CHECK(record.commandsAt(30).size() == 1);
    CHECK(record.commandsAt(11).empty());
    CHECK(record.outcome() == "won");
    CHECK(record.finalTick() == session->getState().getTick().value());
    CHECK(record.finalHash() == session->getState().hash());
}

TEST_CASE("playing a record back gives the same final state", "[replay]") {
    const CampaignService c(project(), MechanicRegistry::withBuiltIns());
    const ReplayRecord record = ReplayRecorder::fromSession(*playGame(c));
    const auto player = ReplayPlayer::create(record, project(), MechanicRegistry::withBuiltIns());
    REQUIRE(player.isOk());

    CHECK(player.value()->verify());
    while (!player.value()->isFinished()) player.value()->step();
    CHECK(player.value()->getState().hash() == record.finalHash());
    CHECK(player.value()->getState().getTick().value() == record.finalTick());
}

TEST_CASE("verify notices a record that does not match the project", "[replay]") {
    const CampaignService c(project(), MechanicRegistry::withBuiltIns());
    const ReplayRecord record = ReplayRecorder::fromSession(*playGame(c));

    GameProject changed = project();
    changed.replaceStructure(changed.findStructure(sid("arrow_tower")).value().withParam("damage", 1));
    const auto player = ReplayPlayer::create(record, changed, MechanicRegistry::withBuiltIns());
    REQUIRE(player.isOk());
    CHECK_FALSE(player.value()->verify());
}

TEST_CASE("verify notices a tampered hash", "[replay]") {
    const CampaignService c(project(), MechanicRegistry::withBuiltIns());
    const ReplayRecord good = ReplayRecorder::fromSession(*playGame(c));
    const ReplayRecord forged(good.levelId(), 0, {}, good.finalTick(), good.finalHash() + 1, good.outcome());
    const auto player = ReplayPlayer::create(forged, project(), MechanicRegistry::withBuiltIns());
    REQUIRE(player.isOk());
    CHECK_FALSE(player.value()->verify());
}

TEST_CASE("seek jumps forward and back", "[replay]") {
    const CampaignService c(project(), MechanicRegistry::withBuiltIns());
    const ReplayRecord record = ReplayRecorder::fromSession(*playGame(c));
    const auto player = ReplayPlayer::create(record, project(), MechanicRegistry::withBuiltIns()).value();

    player->seek(25);
    CHECK(player->getState().getTick().value() == 25);
    CHECK(player->getState().structures().size() == 1);
    const auto hashAt25 = player->getState().hash();

    player->seek(40);
    CHECK(player->getState().structures().size() == 2);

    player->seek(25);
    CHECK(player->getState().getTick().value() == 25);
    CHECK(player->getState().hash() == hashAt25);
}

TEST_CASE("a player stops at the end of the record", "[replay]") {
    const CampaignService c(project(), MechanicRegistry::withBuiltIns());
    const ReplayRecord record = ReplayRecorder::fromSession(*playGame(c));
    const auto player = ReplayPlayer::create(record, project(), MechanicRegistry::withBuiltIns()).value();
    player->seek(1000000);
    CHECK(player->getState().getTick().value() == record.finalTick());
    CHECK(player->isFinished());
}

TEST_CASE("the recorder works without a session and ignores null commands", "[replay]") {
    ReplayRecorder r(lid("level_1"), 7);
    r.onCommand(5, std::make_shared<BuildCommand>(sid("arrow_tower"), HexCoord(2, 1)));
    r.onCommand(5, nullptr);
    const ReplayRecord record = r.finish(100, 42, "won");
    CHECK(record.seed() == 7);
    CHECK(record.commandCount() == 1);
    CHECK(record.finalHash() == 42);
}

TEST_CASE("a record of an unknown level cannot be played", "[replay]") {
    const ReplayRecord record(lid("level_9"), 0, {}, 0, 0, "running");
    CHECK_FALSE(ReplayPlayer::create(record, project(), MechanicRegistry::withBuiltIns()).isOk());
}
