#include <cstdio>
#include <filesystem>

#include <catch2/catch_test_macros.hpp>

#include "td/persistence/InMemoryFileSystem.h"
#include "td/persistence/LocalFileSystem.h"
#include "td/persistence/ProjectRepository.h"
#include "td/persistence/ProjectSerializer.h"

using namespace td::persistence;
using namespace td::defs;
using td::core::HexCoord;
using td::core::MechanicId;

namespace {

MechanicId mech(const char* s) { return MechanicId::tryParse(s).value(); }
StructureId sid(const char* s) { return StructureId::tryParse(s).value(); }
EnemyId eid(const char* s) { return EnemyId::tryParse(s).value(); }
LevelId lid(const char* s) { return LevelId::tryParse(s).value(); }

GameProject sampleProject() {
    GameProject p("demo");
    p.addStructure(StructureType(sid("arrow_tower"), "tower", 50, "physical", mech("hitscan_fire"),
                                 mech("single_target_damage"),
                                 {{"damage", 10}, {"range", 2.5}, {"cooldown", 0.35}}));
    p.addEnemy(EnemyType(eid("grunt"), 30.5, 1.25, 5, {{"fire", 0.25}}));
    LevelDefinition l(lid("level_1"), "First");
    l.width = 5;
    l.height = 3;
    l.road = {HexCoord(0, 0), HexCoord(1, 0), HexCoord(2, 0)};
    l.startCoins = 100;
    l.lives = 5;
    l.waves.emplace_back(1.5, eid("grunt"), 3, 0.75);
    p.addLevel(l);
    return p;
}

}

TEST_CASE("a project survives a round trip through JSON", "[persistence]") {
    const GameProject original = sampleProject();
    const auto back = ProjectSerializer::parse(ProjectSerializer::toJson(original));
    REQUIRE(back.isOk());
    const GameProject& p = back.value();

    CHECK(p.name() == "demo");
    const auto tower = p.findStructure(sid("arrow_tower"));
    REQUIRE(tower.isOk());
    CHECK(tower.value().getCost() == 50);
    CHECK(tower.value().getParam("cooldown").value() == 0.35);
    CHECK(tower.value().fireMechanicId().str() == "hitscan_fire");

    const auto enemy = p.findEnemy(eid("grunt"));
    REQUIRE(enemy.isOk());
    CHECK(enemy.value().maxHealth() == 30.5);
    CHECK(enemy.value().resistanceTo("fire") == 0.25);

    const auto level = p.findLevel(lid("level_1"));
    REQUIRE(level.isOk());
    CHECK(level.value().road.size() == 3);
    CHECK(level.value().road[2] == HexCoord(2, 0));
    CHECK(level.value().lives == 5);
    REQUIRE(level.value().waves.size() == 1);
    CHECK(level.value().waves[0].intervalSeconds == 0.75);
    CHECK(level.value().waves[0].enemyId.str() == "grunt");
}

TEST_CASE("an enemy dodge skill survives a round trip and is optional", "[persistence]") {
    GameProject original = sampleProject();
    original.addEnemy(EnemyType(eid("scout"), 20, 1.5, 8, {}, DodgeSkill{1.2, 0.4, 1.0}));
    const auto back = ProjectSerializer::parse(ProjectSerializer::toJson(original));
    REQUIRE(back.isOk());

    const auto scout = back.value().findEnemy(eid("scout"));
    REQUIRE(scout.isOk());
    REQUIRE(scout.value().dodge().has_value());
    CHECK(scout.value().dodge()->reactionRadius == 1.2);
    CHECK(scout.value().dodge()->sidestep == 0.4);
    CHECK(scout.value().dodge()->cooldownSeconds == 1.0);

    const auto grunt = back.value().findEnemy(eid("grunt"));
    REQUIRE(grunt.isOk());
    CHECK_FALSE(grunt.value().dodge().has_value());
    CHECK(ProjectSerializer::toJson(sampleProject()).find("dodge") == std::string::npos);
}

TEST_CASE("parse names a bad dodge field", "[persistence]") {
    const auto r = ProjectSerializer::parse(
        R"({"name":"x","structures":[],"enemies":[{"id":"g","maxHealth":1,"speed":1,"reward":1,"resistances":{},"dodge":{"reaction":"x","distance":0.3,"cooldown":1}}],"levels":[]})");
    REQUIRE_FALSE(r.isOk());
    CHECK(r.error().code() == "invalidProject");
    CHECK(r.error().fieldPath() == "enemies[0].dodge.reaction");
}

TEST_CASE("writing the same project twice gives the same text", "[persistence]") {
    CHECK(ProjectSerializer::toJson(sampleProject()) == ProjectSerializer::toJson(sampleProject()));
}

TEST_CASE("parse reports broken JSON", "[persistence]") {
    const auto r = ProjectSerializer::parse("{ not json");
    REQUIRE_FALSE(r.isOk());
    CHECK(r.error().code() == "invalidJson");
}

TEST_CASE("parse names the missing field", "[persistence]") {
    const auto r = ProjectSerializer::parse(R"({"name":"x","structures":[{"id":"t"}],"enemies":[],"levels":[]})");
    REQUIRE_FALSE(r.isOk());
    CHECK(r.error().code() == "invalidProject");
    CHECK(r.error().fieldPath() == "structures[0].kind");
}

TEST_CASE("parse rejects a wrong type and a bad id", "[persistence]") {
    auto text = ProjectSerializer::toJson(sampleProject());
    const auto pos = text.find("\"grunt\"");
    REQUIRE(pos != std::string::npos);
    text.replace(pos, 7, "\"Grunt!\"");
    const auto r = ProjectSerializer::parse(text);
    REQUIRE_FALSE(r.isOk());
    CHECK(r.error().code() == "invalidProject");

    const auto wrongType = ProjectSerializer::parse(
        R"({"name":"x","structures":[],"enemies":[{"id":"g","maxHealth":"lots","speed":1,"reward":1,"resistances":{}}],"levels":[]})");
    REQUIRE_FALSE(wrongType.isOk());
    CHECK(wrongType.error().fieldPath() == "enemies[0].maxHealth");
}

TEST_CASE("parse rejects a duplicate id", "[persistence]") {
    const auto r = ProjectSerializer::parse(
        R"({"name":"x","structures":[],"levels":[],"enemies":[
            {"id":"g","maxHealth":1,"speed":1,"reward":1,"resistances":{}},
            {"id":"g","maxHealth":1,"speed":1,"reward":1,"resistances":{}}]})");
    REQUIRE_FALSE(r.isOk());
    CHECK(r.error().fieldPath() == "enemies.g");
}

TEST_CASE("ProjectRepository saves and opens through any file system", "[persistence]") {
    InMemoryFileSystem fs;
    ProjectRepository repo(fs);
    REQUIRE(repo.save(sampleProject(), "projects/demo.json").isOk());
    CHECK(fs.exists("projects/demo.json"));
    const auto opened = repo.open("projects/demo.json");
    REQUIRE(opened.isOk());
    CHECK(opened.value().levels().size() == 1);
}

TEST_CASE("ProjectRepository reports a missing file", "[persistence]") {
    InMemoryFileSystem fs;
    const auto r = ProjectRepository(fs).open("nope.json");
    REQUIRE_FALSE(r.isOk());
    CHECK(r.error().code() == "cannotRead");
}

TEST_CASE("LocalFileSystem writes, creates folders and overwrites", "[persistence]") {
    namespace fs = std::filesystem;
    const fs::path dir = fs::temp_directory_path() / "td_persistence_test";
    fs::remove_all(dir);
    const std::string path = (dir / "a" / "b" / "file.txt").string();

    LocalFileSystem local;
    CHECK_FALSE(local.exists(path));
    REQUIRE(local.writeText(path, "first").isOk());
    REQUIRE(local.writeText(path, "second").isOk());
    CHECK(local.exists(path));
    CHECK(local.readText(path).value() == "second");
    CHECK_FALSE(local.exists(path + ".tmp"));
    CHECK_FALSE(local.readText((dir / "missing").string()).isOk());
    fs::remove_all(dir);
}
