#pragma once
#include <set>
#include <string>

#include "td/core/Result.h"
#include "td/defs/GameProject.h"

namespace td::editor {

class StructureTypeEditor {
public:
    StructureTypeEditor(td::defs::StructureType draft, std::set<td::core::MechanicId> knownMechanics)
        : draft_(std::move(draft)), knownMechanics_(std::move(knownMechanics)) {}

    void setCost(int cost) { draft_ = draft_.withCost(cost); }
    void setParam(const std::string& name, td::core::Scalar value) { draft_ = draft_.withParam(name, value); }

    const td::defs::StructureType& draft() const { return draft_; }

    td::core::Result<td::defs::StructureType> build() const;

    td::core::Result<void> publish(td::defs::GameProject& project) const;

private:
    td::defs::StructureType draft_;
    std::set<td::core::MechanicId> knownMechanics_;
};

}
