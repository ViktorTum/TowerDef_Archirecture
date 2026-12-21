#pragma once
#include <cstdint>
#include <string>
#include <vector>

#include "td/core/Result.h"
#include "td/core/Tick.h"
#include "td/defs/Ids.h"
#include "td/state/Enemy.h"
#include "td/state/PlacedStructure.h"
#include "td/state/Projectile.h"
#include "td/state/Unit.h"

namespace td::state {

enum class Outcome { Running, Won, Lost };
std::string toString(Outcome outcome);

class GameState {
public:

    GameState(td::defs::LevelId levelId, int startCoins, int lives, std::size_t waveGroups);

    const td::defs::LevelId& levelId() const { return levelId_; }

    td::core::Tick getTick() const { return tick_; }
    void advanceTick() { tick_ = tick_.next(); }

    int coins() const { return coins_; }
    void addCoins(int amount) { coins_ += amount; }

    td::core::Result<void> spendCoins(int amount);

    int lives() const { return lives_; }
    void loseLife() { --lives_; }

    Outcome outcome() const { return outcome_; }
    void setOutcome(Outcome outcome) { outcome_ = outcome; }

    const std::vector<Enemy>& enemies() const { return enemies_; }
    std::vector<Enemy>& enemies() { return enemies_; }
    const std::vector<PlacedStructure>& structures() const { return structures_; }
    std::vector<PlacedStructure>& structures() { return structures_; }
    const std::vector<Projectile>& projectiles() const { return projectiles_; }
    std::vector<Projectile>& projectiles() { return projectiles_; }
    const std::vector<Unit>& units() const { return units_; }
    std::vector<Unit>& units() { return units_; }

    int allocateEntityId() { return nextEntityId_++; }
    bool isOccupied(td::core::HexCoord cell) const;

    int spawnedInGroup(std::size_t group) const { return spawned_.at(group); }
    void markSpawned(std::size_t group) { ++spawned_.at(group); }
    std::size_t groupCount() const { return spawned_.size(); }

    GameState clone() const { return *this; }

    std::uint64_t hash() const;

private:
    td::defs::LevelId levelId_;
    td::core::Tick tick_;
    int coins_;
    int lives_;
    Outcome outcome_;
    std::vector<Enemy> enemies_;
    std::vector<PlacedStructure> structures_;
    std::vector<Projectile> projectiles_;
    std::vector<Unit> units_;
    int nextEntityId_;
    std::vector<int> spawned_;
};
}
