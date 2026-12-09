#include "td/persistence/ProjectRepository.h"

#include "td/persistence/ProjectSerializer.h"

namespace td::persistence {

td::core::Result<td::defs::GameProject> ProjectRepository::open(const std::string& path) const {
    const auto text = fs_->readText(path);
    if (!text.isOk()) return td::core::Result<td::defs::GameProject>::failure(text.error());
    return ProjectSerializer::parse(text.value());
}

td::core::Result<void> ProjectRepository::save(const td::defs::GameProject& project,
                                               const std::string& path) {
    return fs_->writeText(path, ProjectSerializer::toJson(project));
}

}  // namespace td::persistence
