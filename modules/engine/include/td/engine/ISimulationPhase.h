#pragma once
#include <string>

#include "td/state/GameState.h"

namespace td::engine {

// One step of a tick: "move the enemies", "let the towers shoot", ... The engine
// runs its phases in a fixed order, so the order of events inside a tick never changes.
class ISimulationPhase {
public:
    virtual ~ISimulationPhase() = default;
    virtual std::string getName() const = 0;
    virtual void execute(td::state::GameState& state) = 0;
};

}  // namespace td::engine
