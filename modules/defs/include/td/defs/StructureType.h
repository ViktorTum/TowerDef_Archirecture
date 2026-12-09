#pragma once
#include <map>
#include <string>

#include "td/core/ConfigId.h"
#include "td/core/Numeric.h"
#include "td/core/Result.h"
#include "td/defs/Ids.h"

namespace td::defs {

// What a kind of structure (a tower) is, as written by the developer in the
// config: its price, which mechanics it uses and its numeric parameters.
// Parameters of a tower: "damage", "range" (tiles), "cooldown" (seconds).
// A plain data class: checking the values is the job of the validation module.
class StructureType {
public:
    StructureType(StructureId id, std::string kind, int cost, std::string damageType,
                  td::core::MechanicId fireMechanicId, td::core::MechanicId damageMechanicId,
                  std::map<std::string, td::core::Scalar> params);

    const StructureId& id() const { return id_; }
    const std::string& kind() const { return kind_; }
    int getCost() const { return cost_; }
    const std::string& damageType() const { return damageType_; }
    const td::core::MechanicId& fireMechanicId() const { return fireMechanicId_; }
    const td::core::MechanicId& damageMechanicId() const { return damageMechanicId_; }
    const std::map<std::string, td::core::Scalar>& params() const { return params_; }

    // Failure (code "missingParam") when the parameter is not set.
    td::core::Result<td::core::Scalar> getParam(const std::string& name) const;

    StructureType withCost(int cost) const;
    StructureType withParam(const std::string& name, td::core::Scalar value) const;

private:
    StructureId id_;
    std::string kind_;
    int cost_;
    std::string damageType_;
    td::core::MechanicId fireMechanicId_;
    td::core::MechanicId damageMechanicId_;
    std::map<std::string, td::core::Scalar> params_;
};

}  // namespace td::defs
