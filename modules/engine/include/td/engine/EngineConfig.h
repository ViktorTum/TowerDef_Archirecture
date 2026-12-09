#pragma once
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "td/core/FixedTimeStep.h"
#include "td/core/HexCoord.h"
#include "td/core/Result.h"
#include "td/defs/GameProject.h"
#include "td/mechanics/MechanicRegistry.h"

namespace td::engine {

// What a tower needs every tick, worked out once when the engine is created:
// parameters read from the config, the cooldown in ticks and the damage mechanic.
struct TowerStats {
    td::core::Scalar damage = 0;
    td::core::Scalar range = 0;
    int cooldownTicks = 1;
    std::string damageType;
    std::shared_ptr<const td::mechanics::IDamageMechanic> damageMechanic;
};

// Everything fixed for the whole level: the project, the level, the route,
// the time step and the ready-to-use tower stats. Built once, never changed,
// shared by all phases.
class EngineConfig {
public:
    // Checks the whole project with the validators first, then that the
    // mechanics of every structure have the right kind, and that the road
    // gives a route from spawn to goal. Returns the first problem it finds.
    static td::core::Result<std::shared_ptr<const EngineConfig>> create(
        const td::defs::GameProject& project, const td::defs::LevelId& levelId,
        const td::mechanics::MechanicRegistry& mechanics, td::core::Scalar dtSeconds);

    const td::defs::GameProject& project() const { return project_; }
    const td::defs::LevelDefinition& level() const { return level_; }
    const td::core::FixedTimeStep& step() const { return step_; }
    const std::vector<td::core::HexCoord>& route() const { return route_; }

    // nullptr for an unknown structure.
    const TowerStats* towerStats(const td::defs::StructureId& id) const;

    // The tick at which enemy number `index` of wave group `group` appears.
    std::int64_t spawnTick(std::size_t group, int index) const { return spawnTicks_[group][index]; }
    int totalEnemies() const { return totalEnemies_; }

private:
    EngineConfig(td::defs::GameProject project, td::defs::LevelDefinition level, td::core::FixedTimeStep step)
        : project_(std::move(project)), level_(std::move(level)), step_(step) {}

    td::defs::GameProject project_;
    td::defs::LevelDefinition level_;
    td::core::FixedTimeStep step_;
    std::vector<td::core::HexCoord> route_;
    std::map<td::defs::StructureId, TowerStats> towers_;
    std::vector<std::vector<std::int64_t>> spawnTicks_;
    int totalEnemies_ = 0;
};

}  // namespace td::engine
