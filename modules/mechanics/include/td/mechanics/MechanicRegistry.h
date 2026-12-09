#pragma once
#include <memory>
#include <set>

#include "td/core/Registry.h"
#include "td/core/Result.h"
#include "td/mechanics/IMechanic.h"

namespace td::mechanics {

// All mechanics the engine knows. Configs refer to them by id; an unknown id
// is found by validation, not by a crash during the game.
class MechanicRegistry {
public:
    // A registry that already holds the mechanics shipped with the engine.
    static MechanicRegistry withBuiltIns();

    // Failure: null pointer or an id that is already taken.
    td::core::Result<void> registerMechanic(std::shared_ptr<const IMechanic> mechanic);

    td::core::Result<std::shared_ptr<const IMechanic>> find(const td::core::MechanicId& id) const;
    bool exists(const td::core::MechanicId& id) const;

    // The mechanic as a damage mechanic, or nullptr when it is missing or of another kind.
    std::shared_ptr<const IDamageMechanic> findDamage(const td::core::MechanicId& id) const;

    std::set<td::core::MechanicId> ids() const;

private:
    td::core::Registry<td::core::MechanicId, std::shared_ptr<const IMechanic>> items_;
};

}  // namespace td::mechanics
