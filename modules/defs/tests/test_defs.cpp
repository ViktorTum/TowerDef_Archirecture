#include <catch2/catch_test_macros.hpp>

#include "td/defs/GameProject.h"

using namespace td::defs;
using td::core::HexCoord;
using td::core::MechanicId;

namespace {

MechanicId mech(const char* s) { return MechanicId::tryParse(s).value(); }
StructureId sid(const char* s) { return StructureId::tryParse(s).value(); }
EnemyId eid(const char* s) { return EnemyId::tryParse(s).value(); }
LevelId lid(const char* s) { return LevelId::tryParse(s).value(); }

StructureType arrowTower() {
    return StructureType(sid("arrow_tower"), "tower", 50, "physical", mech("hitscan_fire"),
                         mech("single_target_damage"),
                         {{"damage", 10}, {"range", 2.5}, {"cooldown", 0.5}});
}

}

TEST_CASE("StructureType returns its parameters", "[defs]") {
    const StructureType t = arrowTower();
    CHECK(t.id().str() == "arrow_tower");
    CHECK(t.getCost() == 50);
    REQUIRE(t.getParam("range").isOk());
    CHECK(t.getParam("range").value() == 2.5);
}

TEST_CASE("StructureType reports a missing parameter with its path", "[defs]") {
    const auto r = arrowTower().getParam("poison");
    REQUIRE_FALSE(r.isOk());
    CHECK(r.error().code() == "missingParam");
    CHECK(r.error().fieldPath() == "structures.arrow_tower.params.poison");
}

TEST_CASE("StructureType with... makes a changed copy and keeps the original", "[defs]") {
    const StructureType a = arrowTower();
    const StructureType b = a.withCost(70).withParam("damage", 99);
    CHECK(a.getCost() == 50);
    CHECK(b.getCost() == 70);
    CHECK(a.getParam("damage").value() == 10);
    CHECK(b.getParam("damage").value() == 99);
}

TEST_CASE("EnemyType resistance defaults to zero", "[defs]") {
    const EnemyType e(eid("grunt"), 30, 1.0, 5, {{"fire", 0.5}});
    CHECK(e.resistanceTo("fire") == 0.5);
    CHECK(e.resistanceTo("physical") == 0);
}

TEST_CASE("EnemyType has no dodge unless it is given one", "[defs]") {
    const EnemyType plain(eid("grunt"), 30, 1.0, 5);
    CHECK_FALSE(plain.dodge().has_value());

    const EnemyType agile(eid("scout"), 20, 1.5, 8, {}, DodgeSkill{1.2, 0.4, 1.0});
    REQUIRE(agile.dodge().has_value());
    CHECK(agile.dodge()->reactionRadius == 1.2);
    CHECK(agile.dodge()->sidestep == 0.4);
    CHECK(agile.dodge()->cooldownSeconds == 1.0);
}

TEST_CASE("LevelDefinition map is a rectangle of offset rows", "[defs]") {
    LevelDefinition level(lid("level_1"), "First");
    level.width = 4;
    level.height = 3;
    CHECK(level.cells().size() == 12);
    CHECK(level.containsCell(HexCoord(0, 0)));
    CHECK(level.containsCell(HexCoord(3, 0)));
    CHECK_FALSE(level.containsCell(HexCoord(4, 0)));
    CHECK(level.containsCell(HexCoord(-1, 2)));
    CHECK_FALSE(level.containsCell(HexCoord(0, 3)));
}

TEST_CASE("LevelDefinition knows its road", "[defs]") {
    LevelDefinition level(lid("level_1"), "First");
    level.road = {HexCoord(0, 0), HexCoord(1, 0)};
    CHECK(level.isRoad(HexCoord(1, 0)));
    CHECK_FALSE(level.isRoad(HexCoord(2, 0)));
}

TEST_CASE("GameProject stores and finds definitions", "[defs]") {
    GameProject p("demo");
    REQUIRE(p.addStructure(arrowTower()).isOk());
    REQUIRE(p.addEnemy(EnemyType(eid("grunt"), 30, 1.0, 5)).isOk());
    REQUIRE(p.addLevel(LevelDefinition(lid("level_1"), "First")).isOk());

    REQUIRE(p.findStructure(sid("arrow_tower")).isOk());
    CHECK(p.findStructure(sid("arrow_tower")).value().getCost() == 50);
    CHECK(p.findEnemy(eid("grunt")).isOk());
    CHECK(p.findLevel(lid("level_1")).value().name == "First");
    CHECK(p.structures().size() == 1);
}

TEST_CASE("GameProject rejects a duplicate id and names the section", "[defs]") {
    GameProject p;
    REQUIRE(p.addStructure(arrowTower()).isOk());
    const auto again = p.addStructure(arrowTower());
    REQUIRE_FALSE(again.isOk());
    CHECK(again.error().code() == "duplicateId");
    CHECK(again.error().fieldPath() == "structures.arrow_tower");
}

TEST_CASE("GameProject reports an unknown id", "[defs]") {
    GameProject p;
    const auto r = p.findEnemy(eid("dragon"));
    REQUIRE_FALSE(r.isOk());
    CHECK(r.error().code() == "unknownId");
    CHECK(r.error().fieldPath() == "enemies.dragon");
}

TEST_CASE("GameProject replaceStructure needs an existing id", "[defs]") {
    GameProject p;
    CHECK_FALSE(p.replaceStructure(arrowTower()).isOk());
    REQUIRE(p.addStructure(arrowTower()).isOk());
    REQUIRE(p.replaceStructure(arrowTower().withCost(80)).isOk());
    CHECK(p.findStructure(sid("arrow_tower")).value().getCost() == 80);
}
