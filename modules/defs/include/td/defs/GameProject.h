#pragma once
#include <string>
#include <utility>

#include "td/core/Registry.h"
#include "td/core/Result.h"
#include "td/defs/EnemyType.h"
#include "td/defs/Ids.h"
#include "td/defs/LevelDefinition.h"
#include "td/defs/StructureType.h"

namespace td::defs {

// Everything a developer configured for one game: structure types, enemy types
// and levels. The root of all definitions; the engine only reads it.
class GameProject {
public:
    explicit GameProject(std::string name = "project") : name_(std::move(name)) {}

    const std::string& name() const { return name_; }
    void setName(std::string name) { name_ = std::move(name); }

    td::core::Result<void> addStructure(StructureType type);
    td::core::Result<void> addEnemy(EnemyType type);
    td::core::Result<void> addLevel(LevelDefinition level);

    // Same id must already exist.
    td::core::Result<void> replaceStructure(StructureType type);

    td::core::Result<StructureType> findStructure(const StructureId& id) const;
    td::core::Result<EnemyType> findEnemy(const EnemyId& id) const;
    td::core::Result<LevelDefinition> findLevel(const LevelId& id) const;

    const td::core::Registry<StructureId, StructureType>& structures() const { return structures_; }
    const td::core::Registry<EnemyId, EnemyType>& enemies() const { return enemies_; }
    const td::core::Registry<LevelId, LevelDefinition>& levels() const { return levels_; }

private:
    std::string name_;
    td::core::Registry<StructureId, StructureType> structures_;
    td::core::Registry<EnemyId, EnemyType> enemies_;
    td::core::Registry<LevelId, LevelDefinition> levels_;
};

}  // namespace td::defs
