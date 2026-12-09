#include "td/persistence/InMemoryFileSystem.h"

#include "td/core/Diagnostic.h"

namespace td::persistence {

bool InMemoryFileSystem::exists(const std::string& path) const { return files_.count(path) != 0; }

td::core::Result<std::string> InMemoryFileSystem::readText(const std::string& path) const {
    const auto it = files_.find(path);
    if (it == files_.end())
        return td::core::Result<std::string>::failure(
            td::core::Diagnostic::error("cannotRead", path, "no such file"));
    return td::core::Result<std::string>::success(it->second);
}

td::core::Result<void> InMemoryFileSystem::writeText(const std::string& path, const std::string& text) {
    files_[path] = text;
    return td::core::Result<void>::success();
}

}  // namespace td::persistence
