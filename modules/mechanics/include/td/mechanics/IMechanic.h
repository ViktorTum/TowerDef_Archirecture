#pragma once
#include <string>

#include "td/core/ConfigId.h"
#include "td/core/Numeric.h"

namespace td::mechanics {

class IMechanic {
public:
    virtual ~IMechanic() = default;
    virtual td::core::MechanicId getId() const = 0;
    virtual std::string getKind() const = 0;
};

class IDamageMechanic : public IMechanic {
public:

    virtual td::core::Scalar computeDamage(td::core::Scalar base, td::core::Scalar resistance) const = 0;
};

}
