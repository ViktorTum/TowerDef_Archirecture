#pragma once
#include "td/commands/Command.h"
#include "td/core/HexCoord.h"
#include "td/defs/Ids.h"

namespace td::commands {

class BuildCommand : public Command {
public:
    BuildCommand(td::defs::StructureId structureId, td::core::HexCoord cell)
        : structureId_(std::move(structureId)), cell_(cell) {}

    const td::defs::StructureId& structureId() const { return structureId_; }
    td::core::HexCoord cell() const { return cell_; }

    std::string type() const override { return "build"; }
    td::core::Result<void> execute(td::state::GameState& state,
                                   const td::defs::GameProject& project) const override;

private:
    td::defs::StructureId structureId_;
    td::core::HexCoord cell_;
};

}
