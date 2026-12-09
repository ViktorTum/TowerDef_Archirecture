#include <cmath>

#include <catch2/catch_test_macros.hpp>

#include "td/spatial/HexGrid.h"
#include "td/spatial/HexLayout.h"
#include "td/spatial/RoutePlanner.h"

using namespace td::spatial;
using td::core::HexCoord;
using td::defs::LevelDefinition;
using td::defs::LevelId;

namespace {
LevelDefinition level() {
    LevelDefinition l(LevelId::tryParse("level_1").value(), "L");
    l.width = 5;
    l.height = 3;
    l.road = {HexCoord(0, 0), HexCoord(1, 0), HexCoord(2, 0), HexCoord(3, 0)};
    return l;
}
}  // namespace

TEST_CASE("HexGrid built from a level has all its cells", "[spatial]") {
    const HexGrid map = HexGrid::mapOf(level());
    CHECK(map.cellCount() == 15);
    CHECK(map.contains(HexCoord(4, 0)));
    CHECK_FALSE(map.contains(HexCoord(5, 0)));
    CHECK(HexGrid::roadOf(level()).cellCount() == 4);
}

TEST_CASE("neighborsInGrid returns only cells of the grid", "[spatial]") {
    const HexGrid road = HexGrid::roadOf(level());
    const auto n = road.neighborsInGrid(HexCoord(1, 0));
    REQUIRE(n.size() == 2);
    CHECK((n[0] == HexCoord(2, 0) || n[1] == HexCoord(2, 0)));
    CHECK(road.neighborsInGrid(HexCoord(9, 9)).empty());
}

TEST_CASE("RoutePlanner follows a straight road", "[spatial]") {
    const RoutePlanner planner(HexGrid::roadOf(level()));
    const auto route = planner.plan(HexCoord(0, 0), HexCoord(3, 0));
    REQUIRE(route.isOk());
    REQUIRE(route.value().size() == 4);
    CHECK(route.value().front() == HexCoord(0, 0));
    CHECK(route.value().back() == HexCoord(3, 0));
    for (std::size_t i = 1; i < route.value().size(); ++i)
        CHECK(route.value()[i].distanceTo(route.value()[i - 1]) == 1);
}

TEST_CASE("RoutePlanner takes the shortcut when the road allows one", "[spatial]") {
    const RoutePlanner planner(HexGrid::fromCells(
        {HexCoord(0, 0), HexCoord(1, 0), HexCoord(2, 0), HexCoord(1, 1), HexCoord(2, 1)}));
    const auto route = planner.plan(HexCoord(0, 0), HexCoord(2, 0));
    REQUIRE(route.isOk());
    CHECK(route.value().size() == 3);
}

TEST_CASE("RoutePlanner reports an end that is off the road", "[spatial]") {
    const RoutePlanner planner(HexGrid::roadOf(level()));
    const auto r = planner.plan(HexCoord(0, 0), HexCoord(0, 2));
    REQUIRE_FALSE(r.isOk());
    CHECK(r.error().code() == "notWalkable");
}

TEST_CASE("RoutePlanner reports a broken road", "[spatial]") {
    const RoutePlanner planner(HexGrid::fromCells({HexCoord(0, 0), HexCoord(1, 0), HexCoord(4, 0)}));
    const auto r = planner.plan(HexCoord(0, 0), HexCoord(4, 0));
    REQUIRE_FALSE(r.isOk());
    CHECK(r.error().code() == "noRoute");
}

TEST_CASE("RoutePlanner gives the same route every time", "[spatial]") {
    const RoutePlanner planner(HexGrid::mapOf(level()));
    const auto a = planner.plan(HexCoord(0, 0), HexCoord(3, 2));
    const auto b = planner.plan(HexCoord(0, 0), HexCoord(3, 2));
    REQUIRE(a.isOk());
    CHECK(a.value() == b.value());
}

TEST_CASE("HexLayout keeps neighbours one unit apart", "[spatial]") {
    const auto origin = HexLayout::toPlane(HexCoord(0, 0));
    for (const HexCoord& n : HexCoord(0, 0).neighbors())
        CHECK(std::abs(HexLayout::toPlane(n).distanceTo(origin) - 1.0) < 1e-9);
    CHECK(std::abs(HexLayout::toPlane(HexCoord(3, 0)).distanceTo(origin) - 3.0) < 1e-9);
}
