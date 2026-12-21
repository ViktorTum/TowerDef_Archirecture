#pragma once
#include <memory>

#include "td/engine/EngineConfig.h"
#include "td/engine/ISimulationPhase.h"

namespace td::engine {

class WaveSpawnPhase : public ISimulationPhase {
public:
    explicit WaveSpawnPhase(std::shared_ptr<const EngineConfig> config) : config_(std::move(config)) {}
    std::string getName() const override { return "waveSpawn"; }
    void execute(td::state::GameState& state) override;

private:
    std::shared_ptr<const EngineConfig> config_;
};

class MovementPhase : public ISimulationPhase {
public:
    explicit MovementPhase(std::shared_ptr<const EngineConfig> config) : config_(std::move(config)) {}
    std::string getName() const override { return "movement"; }
    void execute(td::state::GameState& state) override;

private:
    std::shared_ptr<const EngineConfig> config_;
};

class TowerPhase : public ISimulationPhase {
public:
    explicit TowerPhase(std::shared_ptr<const EngineConfig> config) : config_(std::move(config)) {}
    std::string getName() const override { return "tower"; }
    void execute(td::state::GameState& state) override;

private:
    std::shared_ptr<const EngineConfig> config_;
};

class DodgePhase : public ISimulationPhase {
public:
    explicit DodgePhase(std::shared_ptr<const EngineConfig> config) : config_(std::move(config)) {}
    std::string getName() const override { return "dodge"; }
    void execute(td::state::GameState& state) override;

private:
    std::shared_ptr<const EngineConfig> config_;
};

class ProjectilePhase : public ISimulationPhase {
public:
    explicit ProjectilePhase(std::shared_ptr<const EngineConfig> config) : config_(std::move(config)) {}
    std::string getName() const override { return "projectile"; }
    void execute(td::state::GameState& state) override;

private:
    std::shared_ptr<const EngineConfig> config_;
};

class SpawnerPhase : public ISimulationPhase {
public:
    explicit SpawnerPhase(std::shared_ptr<const EngineConfig> config) : config_(std::move(config)) {}
    std::string getName() const override { return "spawner"; }
    void execute(td::state::GameState& state) override;

private:
    std::shared_ptr<const EngineConfig> config_;
};

class CombatPhase : public ISimulationPhase {
public:
    explicit CombatPhase(std::shared_ptr<const EngineConfig> config) : config_(std::move(config)) {}
    std::string getName() const override { return "combat"; }
    void execute(td::state::GameState& state) override;

private:
    std::shared_ptr<const EngineConfig> config_;
};

class DeathPhase : public ISimulationPhase {
public:
    explicit DeathPhase(std::shared_ptr<const EngineConfig> config) : config_(std::move(config)) {}
    std::string getName() const override { return "death"; }
    void execute(td::state::GameState& state) override;

private:
    std::shared_ptr<const EngineConfig> config_;
};

class EndConditionPhase : public ISimulationPhase {
public:
    explicit EndConditionPhase(std::shared_ptr<const EngineConfig> config) : config_(std::move(config)) {}
    std::string getName() const override { return "endCondition"; }
    void execute(td::state::GameState& state) override;

private:
    std::shared_ptr<const EngineConfig> config_;
};
}
