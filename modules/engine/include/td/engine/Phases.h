#pragma once
#include <memory>

#include "td/engine/EngineConfig.h"
#include "td/engine/ISimulationPhase.h"

namespace td::engine {

// The phases of one tick, in the order the engine runs them.

// 1. Enemies whose time has come appear at the start of the route.
class WaveSpawnPhase : public ISimulationPhase {
public:
    explicit WaveSpawnPhase(std::shared_ptr<const EngineConfig> config) : config_(std::move(config)) {}
    std::string getName() const override { return "waveSpawn"; }
    void execute(td::state::GameState& state) override;

private:
    std::shared_ptr<const EngineConfig> config_;
};

// 2. Enemies walk along the route. One that reaches the goal is removed and costs a life.
class MovementPhase : public ISimulationPhase {
public:
    explicit MovementPhase(std::shared_ptr<const EngineConfig> config) : config_(std::move(config)) {}
    std::string getName() const override { return "movement"; }
    void execute(td::state::GameState& state) override;

private:
    std::shared_ptr<const EngineConfig> config_;
};

// 3. Every tower that is ready shoots the enemy in range that is closest to the goal.
class TowerPhase : public ISimulationPhase {
public:
    explicit TowerPhase(std::shared_ptr<const EngineConfig> config) : config_(std::move(config)) {}
    std::string getName() const override { return "tower"; }
    void execute(td::state::GameState& state) override;

private:
    std::shared_ptr<const EngineConfig> config_;
};

// 4. Dead enemies are removed and their reward is paid.
class DeathPhase : public ISimulationPhase {
public:
    explicit DeathPhase(std::shared_ptr<const EngineConfig> config) : config_(std::move(config)) {}
    std::string getName() const override { return "death"; }
    void execute(td::state::GameState& state) override;

private:
    std::shared_ptr<const EngineConfig> config_;
};

// 5. No lives left: lost. All enemies spawned and none alive: won.
class EndConditionPhase : public ISimulationPhase {
public:
    explicit EndConditionPhase(std::shared_ptr<const EngineConfig> config) : config_(std::move(config)) {}
    std::string getName() const override { return "endCondition"; }
    void execute(td::state::GameState& state) override;

private:
    std::shared_ptr<const EngineConfig> config_;
};

}  // namespace td::engine
