#pragma once
#include <memory>
#include <vector>

#include "td/commands/Command.h"
#include "td/core/DiagnosticList.h"

namespace td::commands {

// Collects commands between ticks and applies them, in the order they were
// sent, at the start of the next tick.
class CommandProcessor {
public:
    // A null command is ignored.
    void submit(std::shared_ptr<const Command> command);

    // Executes and clears everything that is waiting. A command that cannot be
    // done does not stop the others: its Diagnostic goes to the returned list.
    td::core::DiagnosticList processTick(td::state::GameState& state,
                                         const td::defs::GameProject& project);

    std::size_t pendingCount() const { return pending_.size(); }

private:
    std::vector<std::shared_ptr<const Command>> pending_;
};

}  // namespace td::commands
