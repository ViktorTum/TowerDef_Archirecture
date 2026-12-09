#include <algorithm>

#include <catch2/catch_test_macros.hpp>

#include "td/api/GameSession.h"

using namespace td::api;

namespace {

LevelConfig goodLevel() {
    LevelConfig c;
    c.name = "small";
    c.width = 5;
    c.height = 3;
    c.road = {{0, 0}, {1, 0}, {2, 0}, {3, 0}};
    c.startCoins = 30;
    c.goalHealth = 2;
    c.structures = {{"cheap", 10, 1.5, 5, 0.25}};
    c.enemies = {{"fast", 10, 3.0, 4}};
    c.waves = {{"fast", 3, 0.5}};
    return c;
}

bool mentions(const std::vector<std::string>& problems, const std::string& part) {
    return std::any_of(problems.begin(), problems.end(),
                       [&](const std::string& p) { return p.find(part) != std::string::npos; });
}

}  // namespace

TEST_CASE("a valid level loads and is described", "[level]") {
    GameSession s;
    REQUIRE(s.loadLevel(goodLevel()).empty());
    const LevelInfo info = s.levelInfo();
    CHECK(info.name == "small");
    CHECK(info.cells == 15);
    CHECK(info.roadLength == 4);
    CHECK(info.structures == 1);
    CHECK(info.enemies == 1);
    CHECK(info.waves == 1);
}

TEST_CASE("a broken road is reported", "[level]") {
    GameSession s;
    LevelConfig c = goodLevel();
    c.road = {{0, 0}, {2, 0}, {9, 9}};
    const auto problems = s.loadLevel(c);
    CHECK(mentions(problems, "road[1]: not adjacent"));
    CHECK(mentions(problems, "road[2]: outside the map"));
}

TEST_CASE("broken numbers and references are reported", "[level]") {
    GameSession s;
    LevelConfig c = goodLevel();
    c.enemies[0].speed = 0;
    c.waves[0].enemy = "nobody";
    c.structures[0].cost = 0;
    const auto problems = s.loadLevel(c);
    CHECK(mentions(problems, "enemies.fast: speed"));
    CHECK(mentions(problems, "waves[0]: unknown enemy 'nobody'"));
    CHECK(mentions(problems, "structures.cheap: cost"));
}

TEST_CASE("an invalid level changes nothing", "[level]") {
    GameSession s;
    REQUIRE(s.loadLevel(goodLevel()).empty());
    LevelConfig bad = goodLevel();
    bad.name = "other";
    bad.road.clear();
    CHECK_FALSE(s.loadLevel(bad).empty());
    CHECK(s.levelInfo().name == "small");
}

TEST_CASE("the placeholder tick only counts", "[session]") {
    GameSession s;
    CHECK(s.snapshot().tick == 0);
    s.tick();
    s.tick();
    CHECK(s.snapshot().tick == 2);
}
