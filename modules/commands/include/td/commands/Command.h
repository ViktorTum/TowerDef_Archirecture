#pragma once
#include <string>

#include "td/core/Result.h"
#include "td/defs/GameProject.h"
#include "td/state/GameState.h"

namespace td::commands {

class Command {
public:
    virtual ~Command() = default;

    virtual std::string type() const = 0;

    virtual td::core::Result<void> execute(td::state::GameState& state,
                                           const td::defs::GameProject& project) const = 0;
};

}
