#include "td/engine/Phases.h"

#include <algorithm>
#include <cmath>
#include <limits>

#include "td/commands/Placement.h"
#include "td/core/Segment.h"
#include "td/spatial/HexLayout.h"

namespace td::engine {

using td::core::Scalar;
using td::core::Vec2;
using td::state::Enemy;
using td::state::GameState;
using td::state::Outcome;
using td::state::Projectile;
using td::state::PlacedStructure;
using td::state::Unit;

namespace {

constexpr Scalar kHitRadius = 0.3;
constexpr Scalar kRushStep = 0.15;
constexpr Scalar kReturnStep = 0.03;
constexpr int kExtraFlightTicks = 5;
constexpr int kLeadIterations = 4;

constexpr Scalar kBlockGap = 0.4;
constexpr Scalar kUnitReach = 0.6;
constexpr int kMinUnitLimit = 4;

Scalar angleOf(Vec2 v) { return std::atan2(v.y(), v.x()); }

struct Blocker {
    Scalar progress = std::numeric_limits<Scalar>::infinity();
    Unit* unit = nullptr;
    PlacedStructure* structure = nullptr;
};

Blocker nearestBlocker(GameState& state, const EngineConfig& config, const Enemy& enemy) {
    Blocker found;
    for (PlacedStructure& s : state.structures()) {
        if (s.maxHealth() <= 0 || s.isDestroyed()) continue;
        const int index = td::commands::routeIndex(config.route(), s.cell());
        if (index < 0 || index <= enemy.progress() || index >= found.progress) continue;
        found = {static_cast<Scalar>(index), nullptr, &s};
    }
    for (Unit& u : state.units()) {
        if (u.isDead() || u.progress() <= enemy.progress() || u.progress() >= found.progress) continue;
        found = {u.progress(), &u, nullptr};
    }
    return found;
}

void strike(GameState& state, const EngineConfig& config, Enemy& victim, const TowerStats& stats) {
    const Vec2 center = victim.position();
    for (Enemy& enemy : state.enemies()) {
        if (enemy.isDead()) continue;
        if (&enemy != &victim &&
            (stats.splashRadius <= 0 || center.distanceTo(enemy.position()) > stats.splashRadius + 1e-9))
            continue;
        const auto* type = config.project().enemies().find(enemy.typeId());
        const Scalar resistance = type ? type->resistanceTo(stats.damageType) : 0;
        enemy.takeDamage(stats.damageMechanic->computeDamage(stats.damage, resistance));
    }
}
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
        if (type == nullptr) continue;
        const Scalar stop = nearestBlocker(state, *config_, enemy).progress - kBlockGap;
        enemy.advance(std::min(type->speed() * dt, stop - enemy.progress()));
    }
    const auto arrived = std::remove_if(enemies.begin(), enemies.end(),
                                        [](const Enemy& e) { return e.reachedGoal(); });
    for (auto it = arrived; it != enemies.end(); ++it) state.loseLife();
    enemies.erase(arrived, enemies.end());
}

void TowerPhase::execute(GameState& state) {
    for (auto& tower : state.structures()) {
        const TowerStats* stats = config_->towerStats(tower.typeId());
        if (stats == nullptr || stats->kind == "barricade" || stats->kind == "spawner") continue;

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
            strike(state, *config_, *target, *stats);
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
            if (stats != nullptr) strike(state, *config_, *victim, *stats);
            continue;
        }
        p.move();
        if (!p.expired()) flying.push_back(p);
    }
    state.projectiles() = std::move(flying);
}

void SpawnerPhase::execute(GameState& state) {
    for (auto& spawner : state.structures()) {
        const TowerStats* stats = config_->towerStats(spawner.typeId());
        if (stats == nullptr || stats->kind != "spawner") continue;
        if (spawner.cooldownTicksLeft() > 0) spawner.setCooldownTicksLeft(spawner.cooldownTicksLeft() - 1);
        if (spawner.cooldownTicksLeft() > 0) continue;

        const int index = td::commands::spawnIndex(config_->route(), spawner.cell());
        if (index <= 0) continue;
        int alive = 0;
        for (const Unit& u : state.units())
            if (u.ownerId() == spawner.id()) ++alive;
        const int limit = std::max(kMinUnitLimit, stats->unitCount);
        const int fresh = std::min(stats->unitCount, limit - alive);
        const Vec2 from = td::spatial::HexLayout::toPlane(config_->route()[index - 1]);
        const Vec2 to = td::spatial::HexLayout::toPlane(config_->route()[index]);
        for (int i = 0; i < fresh; ++i) {
            const Scalar back = 0.1 + 0.15 * ((alive + i) % 4);
            state.units().emplace_back(state.allocateEntityId(), spawner.id(), spawner.typeId(), index - back,
                                       from + (to - from) * (1 - back), stats->unitHealth, stats->unitDamage);
        }
        spawner.setCooldownTicksLeft(stats->spawnTicks);
    }
}

void CombatPhase::execute(GameState& state) {
    for (Unit& unit : state.units()) {
        unit.setAttackCooldown(unit.attackCooldown() - 1);
        if (unit.isDead() || unit.attackCooldown() > 0) continue;
        Enemy* target = nullptr;
        for (Enemy& enemy : state.enemies()) {
            if (enemy.isDead() || std::abs(enemy.progress() - unit.progress()) > kUnitReach + 1e-9) continue;
            if (target == nullptr || enemy.progress() > target->progress()) target = &enemy;
        }
        if (target == nullptr) continue;
        target->takeDamage(unit.damage());
        unit.setAttackCooldown(config_->attackTicks());
    }

    for (Enemy& enemy : state.enemies()) {
        enemy.setAttackCooldown(enemy.attackCooldown() - 1);
        if (enemy.isDead() || enemy.attackCooldown() > 0) continue;
        const Blocker blocker = nearestBlocker(state, *config_, enemy);
        if (blocker.progress - enemy.progress() > kBlockGap + 1e-9) continue;
        const auto* type = config_->project().enemies().find(enemy.typeId());
        if (type == nullptr) continue;
        if (blocker.unit != nullptr) blocker.unit->takeDamage(type->attackDamage());
        if (blocker.structure != nullptr) blocker.structure->takeDamage(type->attackDamage());
        enemy.setAttackCooldown(config_->attackTicks());
    }

    auto& units = state.units();
    units.erase(std::remove_if(units.begin(), units.end(), [](const Unit& u) { return u.isDead(); }), units.end());
    auto& structures = state.structures();
    structures.erase(std::remove_if(structures.begin(), structures.end(),
                                    [](const PlacedStructure& s) { return s.isDestroyed(); }),
                     structures.end());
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
