#pragma once
#include <string>

#include "td/core/DiagnosticList.h"
#include "td/defs/GameProject.h"
#include "td/mechanics/MechanicRegistry.h"
#include "td/persistence/ProjectRepository.h"

namespace td::editor {

class ProjectWorkspace {
public:
    ProjectWorkspace(td::persistence::IFileSystem& fs, td::mechanics::MechanicRegistry mechanics)
        : repository_(fs), mechanics_(std::move(mechanics)) {}

    void createProject(const std::string& name);
    td::core::Result<void> open(const std::string& path);
    td::core::Result<void> save(const std::string& path);

    const td::defs::GameProject& project() const { return project_; }

    td::defs::GameProject& edit();
    bool isDirty() const { return dirty_; }

    td::core::DiagnosticList validate() const;
    const td::mechanics::MechanicRegistry& mechanics() const { return mechanics_; }

private:
    td::persistence::ProjectRepository repository_;
    td::mechanics::MechanicRegistry mechanics_;
    td::defs::GameProject project_;
    bool dirty_ = false;
};

}
