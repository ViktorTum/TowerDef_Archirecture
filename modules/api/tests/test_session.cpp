#include <algorithm>
#include <cmath>

#include <catch2/catch_test_macros.hpp>

#include "td/api/GameSession.h"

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
