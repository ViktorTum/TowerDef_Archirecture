#pragma once
#include <vector>

#include "td/core/HexCoord.h"
#include "td/core/Result.h"
#include "td/defs/LevelDefinition.h"
#include "td/defs/StructureType.h"
#include "td/state/GameState.h"

namespace td::commands {

int routeIndex(const std::vector<td::core::HexCoord>& route, td::core::HexCoord cell);

int spawnIndex(const std::vector<td::core::HexCoord>& route, td::core::HexCoord cell);

td::core::Result<void> checkPlacement(const td::defs::LevelDefinition& level,
                                      const std::vector<td::core::HexCoord>& route,
                                      const td::defs::StructureType& type, td::core::HexCoord cell);

void placeStructure(td::state::GameState& state, const std::vector<td::core::HexCoord>& route,
                    const td::defs::StructureType& type, td::core::HexCoord cell);
}
