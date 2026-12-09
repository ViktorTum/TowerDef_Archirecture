#pragma once
#include <cstdint>
#include <string>
#include <vector>

#include "td/core/Result.h"
#include "td/core/Tick.h"
#include "td/defs/Ids.h"
#include "td/state/Enemy.h"
#include "td/state/PlacedStructure.h"

namespace td::state {

enum class Outcome { Running, Won, Lost };
std::string toString(Outcome outcome);

// Everything that changes during a level: time, money, lives, enemies and
// towers. Plain data with a few safe operations; the rules of the game live in
// the engine, which changes this object tick by tick.
class GameState {
public:
    // waveGroups: how many enemy groups the level has (the engine counts spawned enemies per group).
    GameState(td::defs::LevelId levelId, int startCoins, int lives, std::size_t waveGroups);

    const td::defs::LevelId& levelId() const { return levelId_; }

    td::core::Tick getTick() const { return tick_; }
    void advanceTick() { tick_ = tick_.next(); }

    int coins() const { return coins_; }
    void addCoins(int amount) { coins_ += amount; }
    // Failure (code "notEnoughCoins") leaves the money unchanged.
    td::core::Result<void> spendCoins(int amount);

    int lives() const { return lives_; }
    void loseLife() { --lives_; }

    Outcome outcome() const { return outcome_; }
    void setOutcome(Outcome outcome) { outcome_ = outcome; }

    const std::vector<Enemy>& enemies() const { return enemies_; }
    std::vector<Enemy>& enemies() { return enemies_; }
    const std::vector<PlacedStructure>& structures() const { return structures_; }
    std::vector<PlacedStructure>& structures() { return structures_; }

    int allocateEntityId() { return nextEntityId_++; }
    bool isOccupied(td::core::HexCoord cell) const;

    int spawnedInGroup(std::size_t group) const { return spawned_.at(group); }
    void markSpawned(std::size_t group) { ++spawned_.at(group); }
    std::size_t groupCount() const { return spawned_.size(); }

    GameState clone() const { return *this; }

    // A number that is the same for two states with the same contents. Used to
    // check that a replay ends in exactly the same place as the original game.
    std::uint64_t hash() const;

private:
    td::defs::LevelId levelId_;
    td::core::Tick tick_;
    int coins_;
    int lives_;
    Outcome outcome_;
    std::vector<Enemy> enemies_;
    std::vector<PlacedStructure> structures_;
    int nextEntityId_;
    std::vector<int> spawned_;
};

}  // namespace td::state
