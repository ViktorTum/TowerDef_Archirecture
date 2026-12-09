#pragma once
#include <map>
#include <string>

#include "td/core/Numeric.h"
#include "td/defs/Ids.h"

namespace td::defs {

// What a kind of enemy is: health, speed (tiles per second), the reward for
// killing it and how much of each damage type it resists (0 = none, 0.5 = half).
class EnemyType {
public:
    EnemyType(EnemyId id, td::core::Scalar maxHealth, td::core::Scalar speed, int reward,
              std::map<std::string, td::core::Scalar> resistances = {});

    const EnemyId& id() const { return id_; }
    td::core::Scalar maxHealth() const { return maxHealth_; }
    td::core::Scalar speed() const { return speed_; }
    int reward() const { return reward_; }
    const std::map<std::string, td::core::Scalar>& resistances() const { return resistances_; }

    // 0 when the damage type is not listed.
    td::core::Scalar resistanceTo(const std::string& damageType) const;

private:
    EnemyId id_;
    td::core::Scalar maxHealth_;
    td::core::Scalar speed_;
    int reward_;
    std::map<std::string, td::core::Scalar> resistances_;
};

}  // namespace td::defs
