#pragma once
#include <string>

#include "td/state/GameState.h"

namespace td::engine {

class ISimulationPhase {
public:
    virtual ~ISimulationPhase() = default;
    virtual std::string getName() const = 0;
    virtual void execute(td::state::GameState& state) = 0;
};

}
