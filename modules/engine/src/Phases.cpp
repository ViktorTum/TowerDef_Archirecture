#include "td/engine/Phases.h"

#include <algorithm>

#include "td/spatial/HexLayout.h"

namespace td::engine {

using td::state::Enemy;
using td::state::GameState;
using td::state::Outcome;

void WaveSpawnPhase::execute(GameState& state) {
    const auto& waves = config_->level().waves;
    const std::int64_t now = state.getTick().value();
    for (std::size_t group = 0; group < waves.size(); ++group) {
        const auto* type = config_->project().enemies().find(waves[group].enemyId);
        if (type == nullptr) continue;  // cannot happen after validation
        while (state.spawnedInGroup(group) < waves[group].count &&
               config_->spawnTick(group, state.spawnedInGroup(group)) <= now) {
            state.enemies().emplace_back(state.allocateEntityId(), type->id(), type->maxHealth(),
                                         config_->route());
            state.markSpawned(group);
        }
    }
}

void MovementPhase::execute(GameState& state) {
    const td::core::Scalar dt = config_->step().seconds();
    auto& enemies = state.enemies();
    for (Enemy& enemy : enemies) {
        const auto* type = config_->project().enemies().find(enemy.typeId());
        if (type != nullptr) enemy.advance(type->speed() * dt);
    }
    const auto arrived = std::remove_if(enemies.begin(), enemies.end(),
                                        [](const Enemy& e) { return e.reachedGoal(); });
    for (auto it = arrived; it != enemies.end(); ++it) state.loseLife();
    enemies.erase(arrived, enemies.end());
}

void TowerPhase::execute(GameState& state) {
    for (auto& tower : state.structures()) {
        const TowerStats* stats = config_->towerStats(tower.typeId());
        if (stats == nullptr) continue;

        if (tower.cooldownTicksLeft() > 0) tower.setCooldownTicksLeft(tower.cooldownTicksLeft() - 1);
        if (tower.cooldownTicksLeft() > 0) continue;

        const td::core::Vec2 origin = td::spatial::HexLayout::toPlane(tower.cell());
        Enemy* target = nullptr;
        for (Enemy& enemy : state.enemies()) {
            if (enemy.isDead()) continue;
            if (origin.distanceTo(enemy.position()) > stats->range + 1e-9) continue;
            if (target == nullptr || enemy.progress() > target->progress()) target = &enemy;
        }
        if (target == nullptr) continue;

        const auto* enemyType = config_->project().enemies().find(target->typeId());
        const td::core::Scalar resistance = enemyType ? enemyType->resistanceTo(stats->damageType) : 0;
        target->takeDamage(stats->damageMechanic->computeDamage(stats->damage, resistance));
        tower.setCooldownTicksLeft(stats->cooldownTicks);
    }
}

void DeathPhase::execute(GameState& state) {
    auto& enemies = state.enemies();
    for (const Enemy& enemy : enemies) {
        if (!enemy.isDead()) continue;
        const auto* type = config_->project().enemies().find(enemy.typeId());
        if (type != nullptr) state.addCoins(type->reward());
    }
    enemies.erase(std::remove_if(enemies.begin(), enemies.end(), [](const Enemy& e) { return e.isDead(); }),
                  enemies.end());
}

void EndConditionPhase::execute(GameState& state) {
    if (state.lives() <= 0) {
        state.setOutcome(Outcome::Lost);
        return;
    }
    int spawned = 0;
    for (std::size_t g = 0; g < state.groupCount(); ++g) spawned += state.spawnedInGroup(g);
    if (spawned >= config_->totalEnemies() && state.enemies().empty()) state.setOutcome(Outcome::Won);
}

}  // namespace td::engine
