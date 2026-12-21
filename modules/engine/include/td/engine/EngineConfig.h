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

struct TowerStats {
    td::core::Scalar damage = 0;
    td::core::Scalar range = 0;
    td::core::Scalar projectileSpeed = 0;
    int cooldownTicks = 1;
    std::string damageType;
    std::shared_ptr<const td::mechanics::IDamageMechanic> damageMechanic;
    td::core::Scalar splashRadius = 0;
    std::string kind;
    td::core::Scalar unitHealth = 0;
    td::core::Scalar unitDamage = 0;
    int unitCount = 0;
    int spawnTicks = 1;
};

struct DodgeStats {
    td::core::Scalar reaction = 0;
    td::core::Scalar sidestep = 0;
    int cooldownTicks = 1;
};

class EngineConfig {
public:

    static td::core::Result<std::shared_ptr<const EngineConfig>> create(
        const td::defs::GameProject& project, const td::defs::LevelId& levelId,
        const td::mechanics::MechanicRegistry& mechanics, td::core::Scalar dtSeconds);

    const td::defs::GameProject& project() const { return project_; }
    const td::defs::LevelDefinition& level() const { return level_; }
    const td::core::FixedTimeStep& step() const { return step_; }
    const std::vector<td::core::HexCoord>& route() const { return route_; }

    const TowerStats* towerStats(const td::defs::StructureId& id) const;
    const DodgeStats* dodgeStats(const td::defs::EnemyId& id) const;

    std::int64_t spawnTick(std::size_t group, int index) const { return spawnTicks_[group][index]; }
    int totalEnemies() const { return totalEnemies_; }
    int attackTicks() const { return attackTicks_; }

private:
    EngineConfig(td::defs::GameProject project, td::defs::LevelDefinition level, td::core::FixedTimeStep step)
        : project_(std::move(project)), level_(std::move(level)), step_(step) {}

    td::defs::GameProject project_;
    td::defs::LevelDefinition level_;
    td::core::FixedTimeStep step_;
    std::vector<td::core::HexCoord> route_;
    std::map<td::defs::StructureId, TowerStats> towers_;
    std::map<td::defs::EnemyId, DodgeStats> dodgers_;
    std::vector<std::vector<std::int64_t>> spawnTicks_;
    int totalEnemies_ = 0;
    int attackTicks_ = 1;
};
}
