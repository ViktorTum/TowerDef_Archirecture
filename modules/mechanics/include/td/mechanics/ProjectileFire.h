#pragma once
#include "td/mechanics/IMechanic.h"

namespace td::mechanics {

class ProjectileFire : public IMechanic {
public:
    td::core::MechanicId getId() const override;
    std::string getKind() const override { return "fire"; }
};

}
