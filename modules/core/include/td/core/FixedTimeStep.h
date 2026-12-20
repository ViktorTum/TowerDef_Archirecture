#pragma once
#include "td/core/Numeric.h"
#include "td/core/Result.h"
#include "td/core/Tick.h"

namespace td::core {

class FixedTimeStep {
public:
    static Result<FixedTimeStep> create(Scalar dtSeconds);

    Scalar seconds() const { return dtSeconds_; }

    Result<Tick> delayToTicks(Scalar seconds) const;

    Result<Tick> intervalToTicks(Scalar seconds) const;

    Scalar ticksToSeconds(Tick ticks) const;

private:
    explicit FixedTimeStep(Scalar dtSeconds) : dtSeconds_(dtSeconds) {}

    Scalar dtSeconds_;
};

}
