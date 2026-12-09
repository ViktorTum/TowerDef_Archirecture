#include "td/spatial/HexLayout.h"

#include <cmath>

namespace td::spatial {

td::core::Vec2 HexLayout::toPlane(td::core::HexCoord cell) {
    // Neighbouring centres are one unit apart, whatever the direction.
    const td::core::Scalar q = cell.q();
    const td::core::Scalar r = cell.r();
    return td::core::Vec2(q + r / 2, r * std::sqrt(3.0) / 2);
}

}  // namespace td::spatial
