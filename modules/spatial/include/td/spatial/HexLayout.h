#pragma once
#include "td/core/HexCoord.h"
#include "td/core/Vec2.h"

namespace td::spatial {

// Where a hex cell is in the continuous plane (pointy-top hexes, one unit =
// the distance between centres of neighbouring cells). Renderers multiply the
// result by their own scale.
class HexLayout {
public:
    static td::core::Vec2 toPlane(td::core::HexCoord cell);
};

}  // namespace td::spatial
