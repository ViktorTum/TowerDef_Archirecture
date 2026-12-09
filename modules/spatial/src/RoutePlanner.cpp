#include "td/spatial/RoutePlanner.h"

#include <algorithm>
#include <deque>
#include <map>

#include "td/core/Diagnostic.h"

namespace td::spatial {

using td::core::Diagnostic;
using td::core::HexCoord;

td::core::Result<std::vector<HexCoord>> RoutePlanner::plan(HexCoord from, HexCoord goal) const {
    using R = td::core::Result<std::vector<HexCoord>>;
    if (!grid_.contains(from) || !grid_.contains(goal))
        return R::failure(Diagnostic::error("notWalkable", "", "start or goal is not on the road"));

    std::map<HexCoord, HexCoord> cameFrom;
    std::deque<HexCoord> queue{from};
    cameFrom.emplace(from, from);
    while (!queue.empty() && cameFrom.count(goal) == 0) {
        const HexCoord current = queue.front();
        queue.pop_front();
        for (const HexCoord& next : grid_.neighborsInGrid(current)) {
            if (cameFrom.emplace(next, current).second) queue.push_back(next);
        }
    }
    if (cameFrom.count(goal) == 0)
        return R::failure(Diagnostic::error("noRoute", "", "there is no way from the start to the goal"));

    std::vector<HexCoord> route;
    for (HexCoord cell = goal;; cell = cameFrom.at(cell)) {
        route.push_back(cell);
        if (cell == from) break;
    }
    std::reverse(route.begin(), route.end());
    return R::success(std::move(route));
}

}  // namespace td::spatial
