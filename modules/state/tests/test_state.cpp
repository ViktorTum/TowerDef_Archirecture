#include <cmath>

#include <catch2/catch_test_macros.hpp>

#include "td/state/GameState.h"
#include "td/state/Projectile.h"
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

}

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

TEST_CASE("Enemy dodges sideways and comes back to the road", "[state]") {
    Enemy e(1, eid("grunt"), 30, {HexCoord(0, 0), HexCoord(1, 0), HexCoord(2, 0)});
    CHECK(e.heading() == 0);
    CHECK(e.canDodge());
    CHECK_FALSE(e.isDodging());

    e.startDodge(0.4, 10);
    CHECK(e.isDodging());
    CHECK_FALSE(e.canDodge());

    e.updateSide(0.15, 0.03);
    CHECK(near(e.sideOffset(), 0.15));
    CHECK(near(e.position().x(), 0));
    CHECK(near(e.position().y(), 0.15));

    e.updateSide(0.15, 0.03);
    e.updateSide(0.15, 0.03);
    CHECK(near(e.sideOffset(), 0.4));
    CHECK_FALSE(e.isDodging());

    e.updateSide(0.15, 0.03);
    CHECK(near(e.sideOffset(), 0.37));
    e.updateSide(0.15, 0.03);
    CHECK(near(e.sideOffset(), 0.34));

    for (int i = 0; i < 20; ++i) e.updateSide(0.15, 0.03);
    CHECK(e.sideOffset() == 0);
}

TEST_CASE("Enemy can dodge again only after the cooldown", "[state]") {
    Enemy e(1, eid("grunt"), 30, road());
    e.startDodge(-0.3, 10);
    for (int i = 0; i < 9; ++i) {
        e.updateSide(0.15, 0.03);
        CHECK_FALSE(e.canDodge());
    }
    e.updateSide(0.15, 0.03);
    CHECK(e.canDodge());
    CHECK(e.sideOffset() < 0);
}

TEST_CASE("Enemy predicts where it will be further along the route", "[state]") {
    Enemy e(1, eid("grunt"), 30, road());
    CHECK(near(e.positionAfter(1.5).x(), 1.5));
    CHECK(near(e.positionAfter(1.5).y(), 0));
    CHECK(near(e.positionAfter(100).x(), 3));
    CHECK(near(e.positionAfter(100).y(), 0));
    CHECK(e.progress() == 0);
}

TEST_CASE("Enemy heading follows the route segment", "[state]") {
    Enemy single(1, eid("grunt"), 30, {HexCoord(2, 2)});
    CHECK(single.heading() == 0);
    CHECK(std::isfinite(single.position().x()));
    CHECK(std::isfinite(single.position().y()));
    single.startDodge(0.3, 5);
    single.updateSide(0.15, 0.03);
    CHECK(std::isfinite(single.position().x()));
    CHECK(std::isfinite(single.position().y()));

    Enemy up(2, eid("grunt"), 30, {HexCoord(0, 0), HexCoord(0, 1)});
    const double expected = std::atan2(std::sqrt(3.0) / 2, 0.5);
    CHECK(near(up.heading(), expected));
    up.advance(100);
    CHECK(up.reachedGoal());
    CHECK(near(up.heading(), expected));
}

TEST_CASE("Projectile flies along its velocity until it runs out of ticks", "[state]") {
    Projectile p(1, 2, 3, sid("arrow_tower"), {0, 0}, {0.5, 0}, 2);
    CHECK(p.id() == 1);
    CHECK(p.towerId() == 2);
    CHECK(p.targetId() == 3);
    CHECK(p.towerType() == sid("arrow_tower"));
    CHECK(p.angle() == 0);
    CHECK_FALSE(p.expired());

    p.move();
    CHECK(near(p.position().x(), 0.5));
    CHECK(near(p.position().y(), 0));
    CHECK(p.ticksLeft() == 1);
    CHECK_FALSE(p.expired());

    p.move();
    CHECK(p.expired());
}

TEST_CASE("Tower facing starts at zero and can be changed", "[state]") {
    PlacedStructure s(1, sid("arrow_tower"), HexCoord(0, 0));
    CHECK(s.facing() == 0);
    s.setFacing(1.25);
    CHECK(s.facing() == 1.25);
}

TEST_CASE("GameState hash sees projectiles, dodges and tower facing", "[state]") {
    GameState a(lid("level_1"), 100, 5, 1);
    a.enemies().emplace_back(1, eid("grunt"), 30, road());
    a.structures().emplace_back(2, sid("arrow_tower"), HexCoord(1, 1));
    GameState b = a.clone();
    CHECK(a.hash() == b.hash());

    GameState withShot = a.clone();
    withShot.projectiles().emplace_back(3, 2, 1, sid("arrow_tower"), td::core::Vec2(0, 0), td::core::Vec2(0.5, 0), 4);
    CHECK(withShot.hash() != a.hash());

    GameState dodged = a.clone();
    dodged.enemies()[0].startDodge(0.4, 10);
    CHECK(dodged.hash() != a.hash());

    GameState turned = a.clone();
    turned.structures()[0].setFacing(0.5);
    CHECK(turned.hash() != a.hash());
}

TEST_CASE("RenderSnapshot copies projectiles", "[state]") {
    GameState s(lid("level_1"), 100, 5, 0);
    s.projectiles().emplace_back(3, 2, 1, sid("arrow_tower"), td::core::Vec2(0, 0), td::core::Vec2(0.5, 0), 4);
    const RenderSnapshot snap = RenderSnapshot::from(s);
    s.projectiles()[0].move();

    REQUIRE(snap.projectiles().size() == 1);
    CHECK(snap.projectiles()[0].id() == 3);
    CHECK(snap.projectiles()[0].ticksLeft() == 4);
}

TEST_CASE("Outcome has readable names", "[state]") {
    CHECK(toString(Outcome::Running) == "running");
    CHECK(toString(Outcome::Won) == "won");
    CHECK(toString(Outcome::Lost) == "lost");
}
