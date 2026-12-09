#include "td/defs/LevelDefinition.h"

#include <algorithm>

namespace td::defs {

bool LevelDefinition::containsCell(td::core::HexCoord cell) const {
    if (cell.r() < 0 || cell.r() >= height) return false;
    const int qStart = -(cell.r() / 2);
    return cell.q() >= qStart && cell.q() < qStart + width;
}

std::vector<td::core::HexCoord> LevelDefinition::cells() const {
    std::vector<td::core::HexCoord> out;
    if (width <= 0 || height <= 0) return out;
    out.reserve(static_cast<std::size_t>(width) * static_cast<std::size_t>(height));
    for (int r = 0; r < height; ++r) {
        const int qStart = -(r / 2);
        for (int q = qStart; q < qStart + width; ++q) out.emplace_back(q, r);
    }
    return out;
}

bool LevelDefinition::isRoad(td::core::HexCoord cell) const {
    return std::find(road.begin(), road.end(), cell) != road.end();
}

}  // namespace td::defs
