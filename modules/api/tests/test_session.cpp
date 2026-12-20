#include <algorithm>
#include <cmath>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "td/api/GameSession.h"
#include "td/spatial/HexLayout.h"

using namespace td::api;

namespace {

LevelConfig goodLevel() {
    LevelConfig c;
    c.name = "small";
    c.width = 6;
    c.height = 3;
    c.road = {{0, 0}, {1, 0}, {2, 0}, {3, 0}, {4, 0}, {5, 0}};
    c.startCoins = 100;
    c.goalHealth = 2;
    c.structures = {{"cheap", 50, 3.0, 10, 0.5}};
    c.enemies = {{"fast", 30, 2.0, 5}};
    c.waves = {{"fast", 3, 1.0, 0.0}};
    return c;
}

bool mentions(const std::vector<std::string>& problems, const std::string& part) {
    return std::any_of(problems.begin(), problems.end(),
                       [&](const std::string& p) { return p.find(part) != std::string::npos; });
}

void run(GameSession& s, double seconds) {
    for (int i = 0; i < static_cast<int>(seconds / 0.05); ++i) s.tick();
}

}

TEST_CASE("a valid level loads and is described", "[level]") {
    GameSession s;
    REQUIRE(s.loadLevel(goodLevel()).empty());
    const LevelInfo info = s.levelInfo();
    CHECK(info.name == "small");
    CHECK(info.cells == 18);
    CHECK(info.roadLength == 6);
    CHECK(info.structures == 1);
    CHECK(info.enemies == 1);
    CHECK(info.waves == 1);
    CHECK(info.startCoins == 100);
    CHECK(info.mapCells.size() == 18);
    CHECK(info.road.size() == 6);
    REQUIRE(info.structureDefs.size() == 1);
    CHECK(info.structureDefs[0].id == "cheap");
    CHECK(info.structureDefs[0].cost == 50);
}

TEST_CASE("a broken road is reported with its place", "[level]") {
    GameSession s;
    LevelConfig c = goodLevel();
    c.road = {{0, 0}, {2, 0}, {9, 9}};
    const auto problems = s.loadLevel(c);
    CHECK(mentions(problems, "road[1]: cell is not adjacent"));
    CHECK(mentions(problems, "road[2]: cell is outside the map"));
}

TEST_CASE("broken numbers and references are reported", "[level]") {
    GameSession s;
    LevelConfig c = goodLevel();
    c.enemies[0].speed = 0;
    c.waves[0].enemy = "nobody";
    c.structures[0].cost = 0;
    const auto problems = s.loadLevel(c);
    CHECK(mentions(problems, "enemies.fast.speed"));
    CHECK(mentions(problems, "unknown enemy"));
    CHECK(mentions(problems, "structures.cheap.cost"));
}

TEST_CASE("bad and repeated ids are reported", "[level]") {
    GameSession s;
    LevelConfig c = goodLevel();
    c.structures.push_back({"Bad Id", 10, 1, 1, 1});
    c.enemies.push_back({"fast", 10, 1, 1});
    const auto problems = s.loadLevel(c);
    CHECK(mentions(problems, "structures.Bad Id: invalid id"));
    CHECK(mentions(problems, "enemies.fast"));
}

TEST_CASE("an invalid level changes nothing", "[level]") {
    GameSession s;
    REQUIRE(s.loadLevel(goodLevel()).empty());
    LevelConfig bad = goodLevel();
    bad.name = "other";
    bad.road.clear();
    CHECK_FALSE(s.loadLevel(bad).empty());
    CHECK(s.levelInfo().name == "small");
    CHECK(s.snapshot().coins == 100);
}

TEST_CASE("before a level is loaded the session is empty and safe", "[session]") {
    GameSession s;
    s.tick();
    s.update(1.0);
    CHECK(s.snapshot().tick == 0);
    CHECK_FALSE(s.build("cheap", 2, 1).empty());
}

TEST_CASE("a started level produces enemies that move", "[session]") {
    GameSession s;
    REQUIRE(s.loadLevel(goodLevel()).empty());
    s.update(0.5);
    const Snapshot snap = s.snapshot();
    CHECK(snap.tick == 10);
    CHECK(snap.outcome == "running");
    REQUIRE(snap.enemies.size() == 1);
    CHECK(snap.enemies[0].type == "fast");
    CHECK(snap.enemies[0].x > 0.5);
    CHECK(snap.enemies[0].health == snap.enemies[0].maxHealth);
}

TEST_CASE("building takes coins and shows the structure in the snapshot", "[session]") {
    GameSession s;
    REQUIRE(s.loadLevel(goodLevel()).empty());
    CHECK(s.build("cheap", 2, 1).empty());
    s.tick();
    const Snapshot snap = s.snapshot();
    CHECK(snap.coins == 50);
    REQUIRE(snap.structures.size() == 1);
    CHECK(snap.structures[0].q == 2);
    CHECK(snap.structures[0].r == 1);
    CHECK(snap.structures[0].type == "cheap");
    CHECK(snap.messages.empty());
}

TEST_CASE("a refused build is explained in the messages of that update", "[session]") {
    GameSession s;
    REQUIRE(s.loadLevel(goodLevel()).empty());
    s.build("cheap", 1, 0);
    s.tick();
    REQUIRE(s.snapshot().messages.size() == 1);
    CHECK(s.snapshot().messages[0].find("road") != std::string::npos);
    CHECK(s.snapshot().structures.empty());
    s.tick();
    CHECK(s.snapshot().messages.empty());
    CHECK_FALSE(s.build("Bad Id", 2, 1).empty());
}

TEST_CASE("without defences the level is lost", "[session]") {
    GameSession s;
    REQUIRE(s.loadLevel(goodLevel()).empty());
    run(s, 10);
    CHECK(s.snapshot().outcome == "lost");
    CHECK(s.snapshot().lives == 0);
}

TEST_CASE("with a tower the level is won and the rewards are paid", "[session]") {
    GameSession s;
    REQUIRE(s.loadLevel(goodLevel()).empty());
    s.build("cheap", 2, 1);
    run(s, 10);
    const Snapshot snap = s.snapshot();
    CHECK(snap.outcome == "won");
    CHECK(snap.lives == 2);
    CHECK(snap.coins == 100 - 50 + 3 * 5);
    CHECK(snap.enemies.empty());
}

TEST_CASE("loading a level again starts from the beginning", "[session]") {
    GameSession s;
    REQUIRE(s.loadLevel(goodLevel()).empty());
    run(s, 10);
    REQUIRE(s.loadLevel(goodLevel()).empty());
    CHECK(s.snapshot().tick == 0);
    CHECK(s.snapshot().outcome == "running");
}

TEST_CASE("a tower with projectile speed shoots visible projectiles", "[projectiles]") {
    GameSession s;
    LevelConfig c = goodLevel();
    c.structures[0].projectileSpeed = 8;
    REQUIRE(s.loadLevel(c).empty());
    s.build("cheap", 2, 1);
    bool seen = false;
    for (int i = 0; i < 40 && !seen; ++i) {
        s.tick();
        const Snapshot snap = s.snapshot();
        if (!snap.projectiles.empty()) {
            seen = true;
            CHECK(snap.projectiles.size() == 1);
            CHECK(snap.projectiles[0].type == "cheap");
        }
    }
    CHECK(seen);
}

TEST_CASE("a tower named arrow_tower reports its projectile type", "[projectiles]") {
    GameSession s;
    LevelConfig c = goodLevel();
    c.structures[0].id = "arrow_tower";
    c.structures[0].projectileSpeed = 8;
    REQUIRE(s.loadLevel(c).empty());
    s.build("arrow_tower", 2, 1);
    s.tick();
    s.tick();
    const Snapshot snap = s.snapshot();
    REQUIRE(snap.projectiles.size() == 1);
    CHECK(snap.projectiles[0].type == "arrow_tower");
}

TEST_CASE("a negative projectile speed is reported", "[projectiles]") {
    GameSession s;
    LevelConfig c = goodLevel();
    c.structures[0].projectileSpeed = -1;
    CHECK(mentions(s.loadLevel(c), "projectileSpeed"));
}

TEST_CASE("without projectile speed damage lands on the tick of the shot", "[projectiles]") {
    GameSession s;
    REQUIRE(s.loadLevel(goodLevel()).empty());
    s.build("cheap", 2, 1);
    for (int i = 0; i < 200; ++i) {
        s.tick();
        const Snapshot snap = s.snapshot();
        REQUIRE(snap.projectiles.empty());
        if (!snap.enemies.empty() && snap.enemies[0].health < snap.enemies[0].maxHealth) {
            CHECK(snap.enemies[0].health == snap.enemies[0].maxHealth - 10);
            CHECK(snap.structures[0].angle != 0);
            return;
        }
    }
    FAIL("the tower never hit an enemy");
}

TEST_CASE("snapshot fields describe projectiles and structures", "[projectiles]") {
    GameSession s;
    LevelConfig c = goodLevel();
    c.structures[0].projectileSpeed = 8;
    REQUIRE(s.loadLevel(c).empty());
    s.build("cheap", 2, 1);
    for (int i = 0; i < 40; ++i) {
        s.tick();
        const Snapshot snap = s.snapshot();
        if (snap.projectiles.empty()) continue;
        const StructureView& tower = snap.structures[0];
        const ProjectileView& shot = snap.projectiles[0];
        CHECK(tower.angle == Catch::Approx(std::atan2(snap.enemies[0].y - tower.y, snap.enemies[0].x - tower.x)).margin(0.5));
        CHECK(std::hypot(shot.x - tower.x, shot.y - tower.y) < 2.0);
        CHECK(shot.angle == Catch::Approx(tower.angle).margin(0.5));
        return;
    }
    FAIL("no projectile was ever shown");
}

TEST_CASE("an enemy view reports its heading along the route", "[session]") {
    GameSession s;
    LevelConfig c = goodLevel();
    c.road = {{0, 0}, {1, 0}, {1, 1}, {1, 2}};
    c.width = 3;
    c.height = 3;
    REQUIRE(s.loadLevel(c).empty());
    s.update(0.2);
    CHECK(s.snapshot().enemies[0].angle == Catch::Approx(0.0).margin(1e-6));
    s.update(1.5);
    const Snapshot snap = s.snapshot();
    REQUIRE_FALSE(snap.enemies.empty());
    const td::core::Vec2 from = td::spatial::HexLayout::toPlane(td::core::HexCoord(1, 0));
    const td::core::Vec2 to = td::spatial::HexLayout::toPlane(td::core::HexCoord(1, 1));
    CHECK(snap.enemies[0].angle == Catch::Approx(std::atan2(to.y() - from.y(), to.x() - from.x())).margin(1e-6));
    CHECK_FALSE(snap.enemies[0].dodging);
}

TEST_CASE("a dodging enemy is flagged in the snapshot", "[dodge]") {
    GameSession s;
    LevelConfig c = goodLevel();
    c.structures[0].projectileSpeed = 8;
    c.structures[0].damage = 1;
    c.enemies[0].health = 1000;
    c.enemies[0].canDodge = true;
    c.enemies[0].dodgeReaction = 3.0;
    c.enemies[0].dodgeDistance = 0.4;
    c.enemies[0].dodgeCooldown = 1.0;
    REQUIRE(s.loadLevel(c).empty());
    s.build("cheap", 2, 1);
    bool dodged = false;
    for (int i = 0; i < 200 && !dodged; ++i) {
        s.tick();
        const Snapshot snap = s.snapshot();
        for (const EnemyView& e : snap.enemies) dodged = dodged || e.dodging;
    }
    CHECK(dodged);
}

TEST_CASE("an enemy with a dodge skill is described in the level info", "[dodge]") {
    GameSession s;
    LevelConfig c = goodLevel();
    c.enemies.push_back({"slippery", 20, 1.0, 5});
    c.enemies.back().canDodge = true;
    c.enemies.back().dodgeReaction = 2.0;
    c.enemies.back().dodgeDistance = 0.3;
    c.enemies.back().dodgeCooldown = 1.0;
    REQUIRE(s.loadLevel(c).empty());
    const LevelInfo info = s.levelInfo();
    REQUIRE(info.enemyDefs.size() == 2);
    CHECK_FALSE(info.enemyDefs[0].canDodge);
    CHECK(info.enemyDefs[1].canDodge);
}

TEST_CASE("an enemy sidestep distance that is too large is reported", "[dodge]") {
    GameSession s;
    LevelConfig c = goodLevel();
    c.enemies[0].canDodge = true;
    c.enemies[0].dodgeReaction = 2.0;
    c.enemies[0].dodgeDistance = 0.9;
    c.enemies[0].dodgeCooldown = 1.0;
    CHECK(mentions(s.loadLevel(c), "dodge.distance"));
}
