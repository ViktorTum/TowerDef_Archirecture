#include "td/engine/Phases.h"

#include <algorithm>
#include <cmath>

#include "td/core/Segment.h"
#include "td/spatial/HexLayout.h"

namespace td::engine {

using td::core::Scalar;
using td::core::Vec2;
using td::state::Enemy;
using td::state::GameState;
using td::state::Outcome;
using td::state::Projectile;

namespace {

constexpr Scalar kHitRadius = 0.3;
constexpr Scalar kRushStep = 0.15;
constexpr Scalar kReturnStep = 0.03;
constexpr int kExtraFlightTicks = 5;
constexpr int kLeadIterations = 4;

Scalar angleOf(Vec2 v) { return std::atan2(v.y(), v.x()); }

}

void WaveSpawnPhase::execute(GameState& state) {
    const auto& waves = config_->level().waves;
    const std::int64_t now = state.getTick().value();
    for (std::size_t group = 0; group < waves.size(); ++group) {
        const auto* type = config_->project().enemies().find(waves[group].enemyId);
        if (type == nullptr) continue;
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
        if (stats->projectileSpeed > 0) {
            const Scalar speed = stats->projectileSpeed;
            const Scalar step = enemyType ? enemyType->speed() * config_->step().seconds() : 0;
            Vec2 aim = target->position();
            Scalar flight = origin.distanceTo(aim) / speed;
            for (int i = 0; i < kLeadIterations; ++i) {
                aim = target->positionAfter(step * flight);
                flight = origin.distanceTo(aim) / speed;
            }
            const Vec2 direction = (aim - origin).normalized();
            state.projectiles().emplace_back(state.allocateEntityId(), tower.id(), target->id(), tower.typeId(),
                                             origin, direction * speed,
                                             static_cast<int>(std::ceil(flight)) + kExtraFlightTicks);
            tower.setFacing(angleOf(direction));
        } else {
            const Scalar resistance = enemyType ? enemyType->resistanceTo(stats->damageType) : 0;
            target->takeDamage(stats->damageMechanic->computeDamage(stats->damage, resistance));
            tower.setFacing(angleOf(target->position() - origin));
        }
        tower.setCooldownTicksLeft(stats->cooldownTicks);
    }
}

void DodgePhase::execute(GameState& state) {
    for (Enemy& enemy : state.enemies()) {
        if (enemy.isDead() || !enemy.canDodge()) continue;
        const DodgeStats* dodge = config_->dodgeStats(enemy.typeId());
        if (dodge == nullptr) continue;
        for (const Projectile& p : state.projectiles()) {
            if (p.targetId() != enemy.id()) continue;
            if (p.position().distanceTo(enemy.position()) > dodge->reaction) continue;
            const Vec2 across(-p.velocity().y(), p.velocity().x());
            const Scalar side = across.dot(enemy.position() - p.position());
            const Scalar away = enemy.normal().dot(across) * side;
            enemy.startDodge(away >= 0 ? dodge->sidestep : -dodge->sidestep, dodge->cooldownTicks);
            break;
        }
    }
    for (Enemy& enemy : state.enemies()) enemy.updateSide(kRushStep, kReturnStep);
}

void ProjectilePhase::execute(GameState& state) {
    std::vector<Projectile> flying;
    for (Projectile p : state.projectiles()) {
        const td::core::Segment path(p.position(), p.position() + p.velocity());
        Enemy* victim = nullptr;
        Scalar nearest = 0;
        for (Enemy& enemy : state.enemies()) {
            if (enemy.isDead() || path.distanceTo(enemy.position()) > kHitRadius) continue;
            const Scalar along = path.projectionOf(enemy.position());
            if (victim == nullptr || along < nearest) {
                victim = &enemy;
                nearest = along;
            }
        }
        if (victim != nullptr) {
            const TowerStats* stats = config_->towerStats(p.towerType());
            const auto* enemyType = config_->project().enemies().find(victim->typeId());
            if (stats != nullptr) {
                const Scalar resistance = enemyType ? enemyType->resistanceTo(stats->damageType) : 0;
                victim->takeDamage(stats->damageMechanic->computeDamage(stats->damage, resistance));
            }
            continue;
        }
        p.move();
        if (!p.expired()) flying.push_back(p);
    }
    state.projectiles() = std::move(flying);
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

}
