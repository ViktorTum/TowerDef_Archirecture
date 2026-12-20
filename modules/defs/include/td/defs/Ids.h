#pragma once
#include "td/core/ConfigId.h"

namespace td::defs {

struct StructureTag {};
struct EnemyTag {};
struct LevelTag {};

using StructureId = td::core::ConfigId<StructureTag>;
using EnemyId = td::core::ConfigId<EnemyTag>;
using LevelId = td::core::ConfigId<LevelTag>;

}
