#pragma once
#include <memory>
#include <vector>

#include "td/commands/Command.h"
#include "td/core/DiagnosticList.h"

namespace td::commands {

class CommandProcessor {
public:

    void submit(std::shared_ptr<const Command> command);

    td::core::DiagnosticList processTick(td::state::GameState& state,
                                         const td::defs::GameProject& project);

    std::size_t pendingCount() const { return pending_.size(); }

private:
    std::vector<std::shared_ptr<const Command>> pending_;
};

}
