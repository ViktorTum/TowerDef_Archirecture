#pragma once
#include <vector>

#include "td/core/HexCoord.h"
#include "td/core/Result.h"
#include "td/spatial/HexGrid.h"

namespace td::spatial {

// Finds the shortest way between two cells that stays inside a grid (the road).
// Among equally short ways the result is always the same one: neighbours are
// tried in the canonical direction order.
class RoutePlanner {
public:
    explicit RoutePlanner(HexGrid walkable) : grid_(std::move(walkable)) {}

    // The route includes both ends. Failure: an end is not in the grid
    // (code "notWalkable") or there is no way (code "noRoute").
    td::core::Result<std::vector<td::core::HexCoord>> plan(td::core::HexCoord from,
                                                           td::core::HexCoord goal) const;

private:
    HexGrid grid_;
};

}  // namespace td::spatial
