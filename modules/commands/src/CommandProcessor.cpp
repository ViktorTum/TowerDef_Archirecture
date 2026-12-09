#include "td/commands/CommandProcessor.h"

namespace td::commands {

void CommandProcessor::submit(std::shared_ptr<const Command> command) {
    if (command) pending_.push_back(std::move(command));
}

td::core::DiagnosticList CommandProcessor::processTick(td::state::GameState& state,
                                                       const td::defs::GameProject& project) {
    td::core::DiagnosticList rejected;
    std::vector<std::shared_ptr<const Command>> batch;
    batch.swap(pending_);
    for (const auto& command : batch) {
        const td::core::Result<void> r = command->execute(state, project);
        if (!r.isOk()) rejected.add(r.error());
    }
    return rejected;
}

}  // namespace td::commands
