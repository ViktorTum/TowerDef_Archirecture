#include "td/commands/Placement.h"

#include <algorithm>

#include "td/core/Diagnostic.h"
#include "td/spatial/HexLayout.h"

namespace td::commands {

using td::core::Diagnostic;
using td::core::HexCoord;
using td::core::Result;

namespace {

Result<void> fail(const char* code, std::string message) {
    return Result<void>::failure(Diagnostic::error(code, "build", std::move(message)));
}

bool isInner(const std::vector<HexCoord>& route, int index) {
    return index > 0 && index + 1 < static_cast<int>(route.size());
}
}

int routeIndex(const std::vector<HexCoord>& route, HexCoord cell) {
    const auto it = std::find(route.begin(), route.end(), cell);
    return it == route.end() ? -1 : static_cast<int>(it - route.begin());
}

int spawnIndex(const std::vector<HexCoord>& route, HexCoord cell) {
    const int own = routeIndex(route, cell);
    if (own >= 0) return own;
    for (std::size_t i = 1; i + 1 < route.size(); ++i)
        if (cell.distanceTo(route[i]) == 1) return static_cast<int>(i);
    return -1;
}

Result<void> checkPlacement(const td::defs::LevelDefinition& level, const std::vector<HexCoord>& route,
                            const td::defs::StructureType& type, HexCoord cell) {
    if (!level.containsCell(cell)) return fail("outsideMap", "the cell is outside the map");
    if (type.kind() == "barricade") {
        if (!isInner(route, routeIndex(route, cell)))
            return fail("offRoute", "barricades go on the enemy path, not on its ends");
    } else if (type.kind() == "spawner") {
        if (level.isRoad(cell)) {
            if (!isInner(route, routeIndex(route, cell)))
                return fail("offRoute", "this spawner goes on the enemy path, not on its ends");
        } else if (spawnIndex(route, cell) < 0) {
            return fail("offRoute", "a spawner must stand on the path or next to it");
        }
    } else if (level.isRoad(cell)) {
        return fail("onRoad", "towers cannot be built on the road");
    }
    return Result<void>::success();
}

void placeStructure(td::state::GameState& state, const std::vector<HexCoord>& route,
                    const td::defs::StructureType& type, HexCoord cell) {
    const td::core::Scalar hp = type.kind() == "barricade" || type.kind() == "spawner"
                                    ? type.getParam("hp").valueOr(0)
                                    : 0;
    const int id = state.allocateEntityId();
    state.structures().emplace_back(id, type.id(), cell, hp);

    const td::core::Scalar unitHp = type.getParam("unitHp").valueOr(0);
    if (type.kind() != "barricade" || unitHp <= 0) return;
    const int index = routeIndex(route, cell);
    if (index <= 0) return;
    const td::core::Scalar progress = index - 0.3;
    const auto from = td::spatial::HexLayout::toPlane(route[index - 1]);
    const auto to = td::spatial::HexLayout::toPlane(route[index]);
    state.units().emplace_back(state.allocateEntityId(), id, type.id(), progress, from + (to - from) * 0.7,
                               unitHp, type.getParam("unitDamage").valueOr(0));
}
}
