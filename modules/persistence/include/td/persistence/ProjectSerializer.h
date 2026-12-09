#pragma once
#include <string>

#include "td/core/Result.h"
#include "td/defs/GameProject.h"

namespace td::persistence {

// GameProject <-> JSON text. The format:
//
//   { "name": "...",
//     "structures": [ { "id", "kind", "cost", "damageType", "fireMechanic",
//                       "damageMechanic", "params": { "damage": 10, ... } } ],
//     "enemies":    [ { "id", "maxHealth", "speed", "reward", "resistances": {...} } ],
//     "levels":     [ { "id", "name", "width", "height", "road": [[q, r], ...],
//                       "startCoins", "lives",
//                       "waves": [ { "startAt", "enemy", "count", "interval" } ] } ] }
//
// parse only checks the shape and the ids; whether the values make sense is
// the validation module's job.
class ProjectSerializer {
public:
    static std::string toJson(const td::defs::GameProject& project);
    static td::core::Result<td::defs::GameProject> parse(const std::string& text);
};

}  // namespace td::persistence
