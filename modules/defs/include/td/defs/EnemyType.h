#pragma once
#include <map>
#include <optional>
#include <string>

#include "td/core/Numeric.h"
#include "td/defs/Ids.h"

namespace td::defs {

struct DodgeSkill {
    td::core::Scalar reactionRadius = 0;
    td::core::Scalar sidestep = 0;
    td::core::Scalar cooldownSeconds = 0;
};

class EnemyType {
public:
    EnemyType(EnemyId id, td::core::Scalar maxHealth, td::core::Scalar speed, int reward,
              std::map<std::string, td::core::Scalar> resistances = {},
              std::optional<DodgeSkill> dodge = std::nullopt,
              td::core::Scalar attackDamage = 5);

    const EnemyId& id() const { return id_; }
    td::core::Scalar maxHealth() const { return maxHealth_; }
    td::core::Scalar speed() const { return speed_; }
    int reward() const { return reward_; }
    td::core::Scalar attackDamage() const { return attackDamage_; }
    const std::map<std::string, td::core::Scalar>& resistances() const { return resistances_; }

    const std::optional<DodgeSkill>& dodge() const { return dodge_; }

    td::core::Scalar resistanceTo(const std::string& damageType) const;

private:
    EnemyId id_;
    td::core::Scalar maxHealth_;
    td::core::Scalar speed_;
    int reward_;
    std::map<std::string, td::core::Scalar> resistances_;
    std::optional<DodgeSkill> dodge_;
    td::core::Scalar attackDamage_;
};
}
