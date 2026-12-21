#include "td/defs/EnemyType.h"

#include <utility>

namespace td::defs {

EnemyType::EnemyType(EnemyId id, td::core::Scalar maxHealth, td::core::Scalar speed, int reward,
                     std::map<std::string, td::core::Scalar> resistances,
                     std::optional<DodgeSkill> dodge, td::core::Scalar attackDamage)
    : id_(std::move(id)),
      maxHealth_(maxHealth),
      speed_(speed),
      reward_(reward),
      resistances_(std::move(resistances)),
      dodge_(dodge),
      attackDamage_(attackDamage) {}

td::core::Scalar EnemyType::resistanceTo(const std::string& damageType) const {
    const auto it = resistances_.find(damageType);
    return it == resistances_.end() ? 0 : it->second;
}
}
