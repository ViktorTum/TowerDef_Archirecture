#pragma once
#include <string>

#include "td/core/ConfigId.h"
#include "td/core/Numeric.h"

namespace td::mechanics {

// A piece of game behaviour that a developer can pick by id in a config:
// "how a tower fires", "how damage is calculated". kind() groups them
// ("fire", "damage"), so a config cannot use a fire mechanic where a damage
// mechanic is expected.
class IMechanic {
public:
    virtual ~IMechanic() = default;
    virtual td::core::MechanicId getId() const = 0;
    virtual std::string getKind() const = 0;
};

// kind "damage": turns the damage of a shot into the damage a target receives.
class IDamageMechanic : public IMechanic {
public:
    // base >= 0, resistance in [0, 1]. Never returns a negative number.
    virtual td::core::Scalar computeDamage(td::core::Scalar base, td::core::Scalar resistance) const = 0;
};

}  // namespace td::mechanics
