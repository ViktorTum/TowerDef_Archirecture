#pragma once
#include <string>

#include "td/core/Result.h"
#include "td/defs/GameProject.h"
#include "td/state/GameState.h"

namespace td::commands {

// Something the player wants to do. A command is a small immutable object, so
// it can be queued, recorded in a replay and executed again later with the
// same effect. The only way a client changes the game is by sending commands.
class Command {
public:
    virtual ~Command() = default;

    // Short name of the kind of command ("build"); used in messages and replays.
    virtual std::string type() const = 0;

    // Applies the command to the state. A command that cannot be done returns a
    // Diagnostic and changes nothing.
    virtual td::core::Result<void> execute(td::state::GameState& state,
                                           const td::defs::GameProject& project) const = 0;
};

}  // namespace td::commands
