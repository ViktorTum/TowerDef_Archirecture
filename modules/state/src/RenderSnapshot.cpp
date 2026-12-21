#include "td/state/RenderSnapshot.h"

namespace td::state {

RenderSnapshot RenderSnapshot::from(const GameState& state) {
    RenderSnapshot s;
    s.tick_ = state.getTick().value();
    s.coins_ = state.coins();
    s.lives_ = state.lives();
    s.outcome_ = state.outcome();
    s.enemies_ = state.enemies();
    s.structures_ = state.structures();
    s.projectiles_ = state.projectiles();
    s.units_ = state.units();
    return s;
}
}
