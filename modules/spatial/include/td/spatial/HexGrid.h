#pragma once
#include <set>
#include <vector>

#include "td/core/HexCoord.h"
#include "td/defs/LevelDefinition.h"

namespace td::spatial {

// A set of hex cells: the whole map, or only the road.
class HexGrid {
public:
    HexGrid() = default;
    explicit HexGrid(std::set<td::core::HexCoord> cells) : cells_(std::move(cells)) {}

    static HexGrid fromCells(const std::vector<td::core::HexCoord>& cells);
    static HexGrid mapOf(const td::defs::LevelDefinition& level);
    static HexGrid roadOf(const td::defs::LevelDefinition& level);

    bool contains(td::core::HexCoord cell) const { return cells_.count(cell) != 0; }
    std::size_t cellCount() const { return cells_.size(); }
    const std::set<td::core::HexCoord>& cells() const { return cells_; }

    // Neighbours that belong to the grid, in the canonical direction order.
    std::vector<td::core::HexCoord> neighborsInGrid(td::core::HexCoord cell) const;

private:
    std::set<td::core::HexCoord> cells_;
};

}  // namespace td::spatial
