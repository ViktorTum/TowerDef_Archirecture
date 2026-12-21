#pragma once
#include <cstdint>
#include <vector>

#include "td/state/GameState.h"

namespace td::state {

class RenderSnapshot {
public:
    static RenderSnapshot from(const GameState& state);

    std::int64_t tick() const { return tick_; }
    int coins() const { return coins_; }
    int lives() const { return lives_; }
    Outcome outcome() const { return outcome_; }
    const std::vector<Enemy>& enemies() const { return enemies_; }
    const std::vector<PlacedStructure>& structures() const { return structures_; }
    const std::vector<Projectile>& projectiles() const { return projectiles_; }
    const std::vector<Unit>& units() const { return units_; }

private:
    RenderSnapshot() = default;

    std::int64_t tick_ = 0;
    int coins_ = 0;
    int lives_ = 0;
    Outcome outcome_ = Outcome::Running;
    std::vector<Enemy> enemies_;
    std::vector<PlacedStructure> structures_;
    std::vector<Projectile> projectiles_;
    std::vector<Unit> units_;
};
}
