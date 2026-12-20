#include "td/editor/ProjectWorkspace.h"

#include "td/validation/ProjectValidator.h"

namespace td::editor {

void ProjectWorkspace::createProject(const std::string& name) {
    project_ = td::defs::GameProject(name);
    dirty_ = true;
}

td::core::Result<void> ProjectWorkspace::open(const std::string& path) {
    auto opened = repository_.open(path);
    if (!opened.isOk()) return td::core::Result<void>::failure(opened.error());
    project_ = opened.value();
    dirty_ = false;
    return td::core::Result<void>::success();
}

td::core::Result<void> ProjectWorkspace::save(const std::string& path) {
    const auto saved = repository_.save(project_, path);
    if (saved.isOk()) dirty_ = false;
    return saved;
}

td::defs::GameProject& ProjectWorkspace::edit() {
    dirty_ = true;
    return project_;
}

td::core::DiagnosticList ProjectWorkspace::validate() const {
    const td::validation::ValidationContext ctx(project_, mechanics_.ids());
    return td::validation::ProjectValidator().validate(project_, ctx);
}

}
