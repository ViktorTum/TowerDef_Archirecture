#include "td/commands/BuildCommand.h"

#include "td/commands/Placement.h"
#include "td/core/Diagnostic.h"
#include "td/spatial/RoutePlanner.h"

namespace td::commands {

using td::core::Diagnostic;
using td::core::Result;

namespace {
Result<void> fail(const char* code, std::string message) {
    return Result<void>::failure(Diagnostic::error(code, "build", std::move(message)));
}
}

Result<void> BuildCommand::execute(td::state::GameState& state, const td::defs::GameProject& project) const {
    if (state.outcome() != td::state::Outcome::Running) return fail("levelFinished", "the level is over");

    const td::defs::LevelDefinition* level = project.levels().find(state.levelId());
    if (level == nullptr) return fail("unknownLevel", "level \"" + state.levelId().str() + "\" is not in the project");
    const td::defs::StructureType* type = project.structures().find(structureId_);
    if (type == nullptr) return fail("unknownStructure", "structure \"" + structureId_.str() + "\" is not in the project");

    std::vector<td::core::HexCoord> route;
    if (type->kind() == "barricade" || type->kind() == "spawner") {
        const auto planned = td::spatial::RoutePlanner(td::spatial::HexGrid::roadOf(*level))
                                 .plan(level->road.front(), level->road.back());
        if (!planned.isOk()) return fail("noRoute", "the level has no path");
        route = planned.value();
    }
    const Result<void> allowed = checkPlacement(*level, route, *type, cell_);
    if (!allowed.isOk()) return allowed;
    if (state.isOccupied(cell_)) return fail("occupied", "the cell is already occupied");

    const Result<void> paid = state.spendCoins(type->getCost());
    if (!paid.isOk()) return paid;

    placeStructure(state, route, *type, cell_);
    return Result<void>::success();
}
}
