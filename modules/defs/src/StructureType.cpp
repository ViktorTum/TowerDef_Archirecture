#include "td/defs/StructureType.h"

#include <utility>

#include "td/core/Diagnostic.h"

namespace td::defs {

StructureType::StructureType(StructureId id, std::string kind, int cost, std::string damageType,
                             td::core::MechanicId fireMechanicId,
                             td::core::MechanicId damageMechanicId,
                             std::map<std::string, td::core::Scalar> params)
    : id_(std::move(id)),
      kind_(std::move(kind)),
      cost_(cost),
      damageType_(std::move(damageType)),
      fireMechanicId_(std::move(fireMechanicId)),
      damageMechanicId_(std::move(damageMechanicId)),
      params_(std::move(params)) {}

td::core::Result<td::core::Scalar> StructureType::getParam(const std::string& name) const {
    const auto it = params_.find(name);
    if (it == params_.end())
        return td::core::Result<td::core::Scalar>::failure(td::core::Diagnostic::error(
            "missingParam", "structures." + id_.str() + ".params." + name,
            "parameter \"" + name + "\" is not set"));
    return td::core::Result<td::core::Scalar>::success(it->second);
}

StructureType StructureType::withCost(int cost) const {
    StructureType copy = *this;
    copy.cost_ = cost;
    return copy;
}

StructureType StructureType::withParam(const std::string& name, td::core::Scalar value) const {
    StructureType copy = *this;
    copy.params_[name] = value;
    return copy;
}

}  // namespace td::defs
