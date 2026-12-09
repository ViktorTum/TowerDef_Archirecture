#include "td/commands/BuildCommand.h"

#include "td/core/Diagnostic.h"

namespace td::commands {

using td::core::Diagnostic;
using td::core::Result;

namespace {
Result<void> fail(const char* code, std::string message) {
    return Result<void>::failure(Diagnostic::error(code, "build", std::move(message)));
}
}  // namespace

Result<void> BuildCommand::execute(td::state::GameState& state, const td::defs::GameProject& project) const {
    if (state.outcome() != td::state::Outcome::Running) return fail("levelFinished", "the level is over");

    const td::defs::LevelDefinition* level = project.levels().find(state.levelId());
    if (level == nullptr) return fail("unknownLevel", "level \"" + state.levelId().str() + "\" is not in the project");
    const td::defs::StructureType* type = project.structures().find(structureId_);
    if (type == nullptr) return fail("unknownStructure", "structure \"" + structureId_.str() + "\" is not in the project");

    if (!level->containsCell(cell_)) return fail("outsideMap", "the cell is outside the map");
    if (level->isRoad(cell_)) return fail("onRoad", "towers cannot be built on the road");
    if (state.isOccupied(cell_)) return fail("occupied", "the cell is already occupied");

    const Result<void> paid = state.spendCoins(type->getCost());
    if (!paid.isOk()) return paid;

    state.structures().emplace_back(state.allocateEntityId(), structureId_, cell_);
    return Result<void>::success();
}

}  // namespace td::commands
