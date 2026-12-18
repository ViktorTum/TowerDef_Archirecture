#pragma once
#include <memory>
#include <set>

#include "td/core/Registry.h"
#include "td/core/Result.h"
#include "td/mechanics/IMechanic.h"

namespace td::mechanics {

class MechanicRegistry {
public:

    static MechanicRegistry withBuiltIns();

    td::core::Result<void> registerMechanic(std::shared_ptr<const IMechanic> mechanic);

    td::core::Result<std::shared_ptr<const IMechanic>> find(const td::core::MechanicId& id) const;
    bool exists(const td::core::MechanicId& id) const;

    std::shared_ptr<const IDamageMechanic> findDamage(const td::core::MechanicId& id) const;

    std::set<td::core::MechanicId> ids() const;

private:
    td::core::Registry<td::core::MechanicId, std::shared_ptr<const IMechanic>> items_;
};

}
