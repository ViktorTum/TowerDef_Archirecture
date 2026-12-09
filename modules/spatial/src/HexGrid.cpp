#include "td/spatial/HexGrid.h"

namespace td::spatial {

HexGrid HexGrid::fromCells(const std::vector<td::core::HexCoord>& cells) {
    return HexGrid(std::set<td::core::HexCoord>(cells.begin(), cells.end()));
}

HexGrid HexGrid::mapOf(const td::defs::LevelDefinition& level) { return fromCells(level.cells()); }

HexGrid HexGrid::roadOf(const td::defs::LevelDefinition& level) { return fromCells(level.road); }

std::vector<td::core::HexCoord> HexGrid::neighborsInGrid(td::core::HexCoord cell) const {
    std::vector<td::core::HexCoord> out;
    for (const td::core::HexCoord& n : cell.neighbors())
        if (contains(n)) out.push_back(n);
    return out;
}

}  // namespace td::spatial
