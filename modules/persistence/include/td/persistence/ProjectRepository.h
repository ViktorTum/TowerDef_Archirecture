#pragma once
#include <string>

#include "td/core/Result.h"
#include "td/defs/GameProject.h"
#include "td/persistence/IFileSystem.h"

namespace td::persistence {

class ProjectRepository {
public:
    explicit ProjectRepository(IFileSystem& fs) : fs_(&fs) {}

    td::core::Result<td::defs::GameProject> open(const std::string& path) const;
    td::core::Result<void> save(const td::defs::GameProject& project, const std::string& path);

private:
    IFileSystem* fs_;
};

}
