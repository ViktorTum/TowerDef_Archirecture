#pragma once
#include "td/core/ConfigId.h"

namespace td::defs {

// One tag per kind of entity, so a StructureId cannot be passed where an
// EnemyId is expected: that is a compile error, not a runtime bug.
struct StructureTag {};
struct EnemyTag {};
struct LevelTag {};

using StructureId = td::core::ConfigId<StructureTag>;
using EnemyId = td::core::ConfigId<EnemyTag>;
using LevelId = td::core::ConfigId<LevelTag>;

}  // namespace td::defs
