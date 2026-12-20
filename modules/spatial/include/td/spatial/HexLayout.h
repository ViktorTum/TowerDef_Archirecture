#pragma once
#include "td/core/HexCoord.h"
#include "td/core/Vec2.h"

namespace td::spatial {

class HexLayout {
public:
    static td::core::Vec2 toPlane(td::core::HexCoord cell);
};

}
