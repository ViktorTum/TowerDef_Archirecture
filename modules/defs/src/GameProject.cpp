#include "td/defs/GameProject.h"

#include <utility>

#include "td/core/Diagnostic.h"

namespace td::defs {

namespace {

template <class T, class Id, class Reg>
td::core::Result<T> findIn(const Reg& registry, const Id& id, const char* section) {
    const T* found = registry.find(id);
    if (found == nullptr)
        return td::core::Result<T>::failure(td::core::Diagnostic::error(
            "unknownId", std::string(section) + "." + id.str(),
            std::string("no entry \"") + id.str() + "\" in " + section));
    return td::core::Result<T>::success(*found);
}

td::core::Result<void> withPath(td::core::Result<void> r, const char* section, const std::string& id) {
    if (r.isOk()) return r;
    return td::core::Result<void>::failure(td::core::Diagnostic::error(
        r.error().code(), std::string(section) + "." + id, r.error().message()));
}

}  // namespace

td::core::Result<void> GameProject::addStructure(StructureType type) {
    StructureId id = type.id();
    return withPath(structures_.add(id, std::move(type)), "structures", id.str());
}

td::core::Result<void> GameProject::addEnemy(EnemyType type) {
    EnemyId id = type.id();
    return withPath(enemies_.add(id, std::move(type)), "enemies", id.str());
}

td::core::Result<void> GameProject::addLevel(LevelDefinition level) {
    LevelId id = level.id;
    return withPath(levels_.add(id, std::move(level)), "levels", id.str());
}

td::core::Result<void> GameProject::replaceStructure(StructureType type) {
    StructureId id = type.id();
    return withPath(structures_.replace(id, std::move(type)), "structures", id.str());
}

td::core::Result<StructureType> GameProject::findStructure(const StructureId& id) const {
    return findIn<StructureType>(structures_, id, "structures");
}

td::core::Result<EnemyType> GameProject::findEnemy(const EnemyId& id) const {
    return findIn<EnemyType>(enemies_, id, "enemies");
}

td::core::Result<LevelDefinition> GameProject::findLevel(const LevelId& id) const {
    return findIn<LevelDefinition>(levels_, id, "levels");
}

}  // namespace td::defs
