#pragma once
#include <vector>

#include "td/core/HexCoord.h"
#include "td/core/Result.h"
#include "td/spatial/HexGrid.h"

namespace td::spatial {

class RoutePlanner {
public:
    explicit RoutePlanner(HexGrid walkable) : grid_(std::move(walkable)) {}

    td::core::Result<std::vector<td::core::HexCoord>> plan(td::core::HexCoord from,
                                                           td::core::HexCoord goal) const;

private:
    HexGrid grid_;
};

}
