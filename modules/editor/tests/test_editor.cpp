#include <catch2/catch_test_macros.hpp>

#include "td/commands/BuildCommand.h"
#include "td/editor/ProjectWorkspace.h"
#include "td/editor/StructureTypeEditor.h"
#include "td/editor/TestSession.h"
#include "td/persistence/InMemoryFileSystem.h"

using namespace td::editor;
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

StructureType tower() {
    return StructureType(sid("arrow_tower"), "tower", 50, "physical", mech("hitscan_fire"),
                         mech("single_target_damage"), {{"damage", 10}, {"range", 3}, {"cooldown", 0.5}});
}

GameProject fullProject() {
    GameProject p("demo");
    p.addStructure(tower());
    p.addEnemy(EnemyType(eid("grunt"), 30, 2, 5));
    LevelDefinition l(lid("level_1"), "First");
    l.width = 6;
    l.height = 3;
    for (int q = 0; q < 6; ++q) l.road.emplace_back(q, 0);
    l.startCoins = 100;
    l.lives = 2;
    l.waves.emplace_back(0.0, eid("grunt"), 3, 1.0);
    p.addLevel(l);
    return p;
}

std::set<MechanicId> known() { return MechanicRegistry::withBuiltIns().ids(); }

}

TEST_CASE("a new workspace project starts unsaved and empty", "[editor]") {
    td::persistence::InMemoryFileSystem fs;
    ProjectWorkspace w(fs, MechanicRegistry::withBuiltIns());
    CHECK_FALSE(w.isDirty());
    w.createProject("my_game");
    CHECK(w.project().name() == "my_game");
    CHECK(w.isDirty());
    CHECK(w.validate().hasErrors());
}

TEST_CASE("the workspace saves, reopens and tracks unsaved changes", "[editor]") {
    td::persistence::InMemoryFileSystem fs;
    ProjectWorkspace w(fs, MechanicRegistry::withBuiltIns());
    w.createProject("demo");
    w.edit() = fullProject();
    CHECK(w.isDirty());
    CHECK_FALSE(w.validate().hasErrors());

    REQUIRE(w.save("demo.json").isOk());
    CHECK_FALSE(w.isDirty());

    ProjectWorkspace other(fs, MechanicRegistry::withBuiltIns());
    REQUIRE(other.open("demo.json").isOk());
    CHECK(other.project().structures().size() == 1);
    CHECK_FALSE(other.isDirty());
}

TEST_CASE("a failed open keeps the current project", "[editor]") {
    td::persistence::InMemoryFileSystem fs;
    ProjectWorkspace w(fs, MechanicRegistry::withBuiltIns());
    w.createProject("mine");
    CHECK_FALSE(w.open("missing.json").isOk());
    CHECK(w.project().name() == "mine");
}

TEST_CASE("validate reports a problem with a mechanic the engine does not know", "[editor]") {
    td::persistence::InMemoryFileSystem fs;
    ProjectWorkspace w(fs, MechanicRegistry());
    w.edit() = fullProject();
    CHECK(w.validate().hasErrors());
}

TEST_CASE("the editor changes a draft, not the original", "[editor]") {
    StructureTypeEditor ed(tower(), known());
    ed.setCost(80);
    ed.setParam("range", 4.5);
    CHECK(ed.draft().getCost() == 80);
    CHECK(ed.draft().getParam("range").value() == 4.5);
    CHECK(tower().getCost() == 50);
}

TEST_CASE("publish adds a new structure and replaces an existing one", "[editor]") {
    GameProject p = fullProject();
    StructureTypeEditor ed(tower(), known());
    ed.setCost(70);
    REQUIRE(ed.publish(p).isOk());
    CHECK(p.findStructure(sid("arrow_tower")).value().getCost() == 70);
    CHECK(p.structures().size() == 1);

    GameProject empty("empty");
    REQUIRE(StructureTypeEditor(tower(), known()).publish(empty).isOk());
    CHECK(empty.structures().size() == 1);
}

TEST_CASE("publish refuses an invalid draft and leaves the project alone", "[editor]") {
    GameProject p = fullProject();
    StructureTypeEditor ed(tower(), known());
    ed.setCost(0);
    ed.setParam("cooldown", 0.001);
    const auto r = ed.publish(p);
    REQUIRE_FALSE(r.isOk());
    CHECK(r.error().code() == "outOfRange");
    CHECK(p.findStructure(sid("arrow_tower")).value().getCost() == 50);
    CHECK_FALSE(ed.build().isOk());
}

TEST_CASE("a test session plays a level of the project being edited", "[editor]") {
    TestSession t;
    CHECK_FALSE(t.isRunning());
    CHECK(t.getSnapshot().error().code() == "notStarted");

    const GameProject p = fullProject();
    REQUIRE(t.start(p, "level_1", MechanicRegistry::withBuiltIns()).isOk());
    CHECK(t.isRunning());
    t.submit(std::make_shared<BuildCommand>(sid("arrow_tower"), HexCoord(2, 1)));
    t.advance(2.0);
    const auto snap = t.getSnapshot();
    REQUIRE(snap.isOk());
    CHECK(snap.value().tick() == 40);
    CHECK(snap.value().structures().size() == 1);
    CHECK_FALSE(snap.value().enemies().empty());
}

TEST_CASE("a test session reports why a level cannot start", "[editor]") {
    TestSession t;
    const GameProject p = fullProject();
    CHECK(t.start(p, "level_9", MechanicRegistry::withBuiltIns()).error().code() == "unknownId");
    CHECK(t.start(p, "Bad Id", MechanicRegistry::withBuiltIns()).error().code() == "invalidId");
    CHECK(t.start(p, "level_1", MechanicRegistry()).error().code() == "unknownMechanic");
    CHECK_FALSE(t.isRunning());
}
