#include "td/mechanics/MechanicRegistry.h"

#include "td/core/Diagnostic.h"
#include "td/mechanics/HitscanFire.h"
#include "td/mechanics/ProjectileFire.h"
#include "td/mechanics/SingleTargetDamage.h"

namespace td::mechanics {

using td::core::Diagnostic;

MechanicRegistry MechanicRegistry::withBuiltIns() {
    MechanicRegistry registry;
    registry.registerMechanic(std::make_shared<HitscanFire>());
    registry.registerMechanic(std::make_shared<ProjectileFire>());
    registry.registerMechanic(std::make_shared<SingleTargetDamage>());
    return registry;
}

td::core::Result<void> MechanicRegistry::registerMechanic(std::shared_ptr<const IMechanic> mechanic) {
    if (!mechanic)
        return td::core::Result<void>::failure(Diagnostic::error("nullMechanic", "", "mechanic is null"));
    const td::core::MechanicId id = mechanic->getId();
    return items_.add(id, std::move(mechanic));
}

td::core::Result<std::shared_ptr<const IMechanic>> MechanicRegistry::find(
    const td::core::MechanicId& id) const {
    const auto* found = items_.find(id);
    if (found == nullptr)
        return td::core::Result<std::shared_ptr<const IMechanic>>::failure(Diagnostic::error(
            "unknownMechanic", id.str(), "no mechanic \"" + id.str() + "\""));
    return td::core::Result<std::shared_ptr<const IMechanic>>::success(*found);
}

bool MechanicRegistry::exists(const td::core::MechanicId& id) const { return items_.contains(id); }

std::shared_ptr<const IDamageMechanic> MechanicRegistry::findDamage(const td::core::MechanicId& id) const {
    const auto* found = items_.find(id);
    if (found == nullptr) return nullptr;
    return std::dynamic_pointer_cast<const IDamageMechanic>(*found);
}

std::set<td::core::MechanicId> MechanicRegistry::ids() const {
    std::set<td::core::MechanicId> out;
    for (const auto& item : items_) out.insert(item.first);
    return out;
}

}
