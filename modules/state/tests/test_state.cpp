#include <cmath>

#include <catch2/catch_test_macros.hpp>

#include "td/state/GameState.h"
#include "td/state/RenderSnapshot.h"

using namespace td::state;
using td::core::HexCoord;
using td::defs::EnemyId;
using td::defs::LevelId;
using td::defs::StructureId;

namespace {

EnemyId eid(const char* s) { return EnemyId::tryParse(s).value(); }
LevelId lid(const char* s) { return LevelId::tryParse(s).value(); }
StructureId sid(const char* s) { return StructureId::tryParse(s).value(); }

std::vector<HexCoord> road() { return {HexCoord(0, 0), HexCoord(1, 0), HexCoord(2, 0), HexCoord(3, 0)}; }

bool near(double a, double b) { return std::abs(a - b) < 1e-9; }

}  // namespace

TEST_CASE("Enemy starts at the first cell with full health", "[state]") {
    const Enemy e(1, eid("grunt"), 30, road());
    CHECK(e.health() == 30);
    CHECK(e.currentCell() == HexCoord(0, 0));
    CHECK(e.progress() == 0);
    CHECK_FALSE(e.reachedGoal());
    CHECK_FALSE(e.isDead());
}

TEST_CASE("Enemy rejects an empty route", "[state]") {
    CHECK_THROWS_AS(Enemy(1, eid("grunt"), 30, {}), std::invalid_argument);
}

TEST_CASE("Enemy moves between cells and its position is interpolated", "[state]") {
    Enemy e(1, eid("grunt"), 30, road());
    e.advance(1.5);
    CHECK(e.currentCell() == HexCoord(1, 0));
    CHECK(near(e.position().x(), 1.5));
    CHECK(near(e.position().y(), 0));
}

TEST_CASE("Enemy stops at the goal and never goes past it", "[state]") {
    Enemy e(1, eid("grunt"), 30, road());
    e.advance(100);
    CHECK(e.reachedGoal());
    CHECK(e.progress() == 3);
    CHECK(e.currentCell() == HexCoord(3, 0));
    e.advance(-5);
    CHECK(e.progress() == 3);
}

TEST_CASE("Enemy with a one-cell route is already at its goal", "[state]") {
    Enemy e(1, eid("grunt"), 30, {HexCoord(2, 2)});
    CHECK(e.reachedGoal());
    CHECK(e.currentCell() == HexCoord(2, 2));
}

TEST_CASE("Enemy takes damage and dies, negative damage is ignored", "[state]") {
    Enemy e(1, eid("grunt"), 30, road());
    e.takeDamage(-10);
    CHECK(e.health() == 30);
    e.takeDamage(12);
    CHECK(e.health() == 18);
    CHECK_FALSE(e.isDead());
    e.takeDamage(18);
    CHECK(e.isDead());
}

TEST_CASE("GameState spends coins only when there are enough", "[state]") {
    GameState s(lid("level_1"), 100, 5, 1);
    REQUIRE(s.spendCoins(60).isOk());
    CHECK(s.coins() == 40);
    const auto r = s.spendCoins(41);
    REQUIRE_FALSE(r.isOk());
    CHECK(r.error().code() == "notEnoughCoins");
    CHECK(s.coins() == 40);
}

TEST_CASE("GameState counts ticks, lives and spawned enemies", "[state]") {
    GameState s(lid("level_1"), 0, 3, 2);
    CHECK(s.getTick().value() == 0);
    s.advanceTick();
    s.advanceTick();
    CHECK(s.getTick().value() == 2);
    s.loseLife();
    CHECK(s.lives() == 2);
    s.markSpawned(1);
    s.markSpawned(1);
    CHECK(s.spawnedInGroup(0) == 0);
    CHECK(s.spawnedInGroup(1) == 2);
    CHECK(s.groupCount() == 2);
    CHECK(s.allocateEntityId() == 1);
    CHECK(s.allocateEntityId() == 2);
}

TEST_CASE("GameState knows which cells are taken", "[state]") {
    GameState s(lid("level_1"), 0, 3, 0);
    s.structures().emplace_back(1, sid("arrow_tower"), HexCoord(2, 1));
    CHECK(s.isOccupied(HexCoord(2, 1)));
    CHECK_FALSE(s.isOccupied(HexCoord(0, 0)));
}

TEST_CASE("GameState hash is equal for equal states and changes with the content", "[state]") {
    GameState a(lid("level_1"), 100, 5, 1);
    GameState b(lid("level_1"), 100, 5, 1);
    CHECK(a.hash() == b.hash());

    b.addCoins(1);
    CHECK(a.hash() != b.hash());

    GameState c = a.clone();
    CHECK(c.hash() == a.hash());
    c.enemies().emplace_back(1, eid("grunt"), 30, road());
    CHECK(c.hash() != a.hash());
    GameState d = c.clone();
    d.enemies()[0].advance(0.1);
    CHECK(d.hash() != c.hash());
}

TEST_CASE("clone gives an independent copy", "[state]") {
    GameState a(lid("level_1"), 100, 5, 0);
    GameState b = a.clone();
    b.addCoins(50);
    CHECK(a.coins() == 100);
}

TEST_CASE("RenderSnapshot is a frozen copy of the state", "[state]") {
    GameState s(lid("level_1"), 100, 5, 0);
    s.enemies().emplace_back(1, eid("grunt"), 30, road());
    s.advanceTick();
    const RenderSnapshot snap = RenderSnapshot::from(s);

    s.addCoins(999);
    s.enemies()[0].advance(2);
    s.setOutcome(Outcome::Lost);

    CHECK(snap.tick() == 1);
    CHECK(snap.coins() == 100);
    CHECK(snap.lives() == 5);
    CHECK(snap.outcome() == Outcome::Running);
    REQUIRE(snap.enemies().size() == 1);
    CHECK(snap.enemies()[0].progress() == 0);
}

TEST_CASE("Outcome has readable names", "[state]") {
    CHECK(toString(Outcome::Running) == "running");
    CHECK(toString(Outcome::Won) == "won");
    CHECK(toString(Outcome::Lost) == "lost");
}
