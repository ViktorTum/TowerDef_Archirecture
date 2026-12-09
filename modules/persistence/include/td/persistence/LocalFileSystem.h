#pragma once
#include "td/persistence/IFileSystem.h"

namespace td::persistence {

// Files on disk. Paths are UTF-8. A write goes to a temporary file first and is
// then renamed over the target, so a crash cannot leave half a file behind.
// Missing folders are created.
class LocalFileSystem : public IFileSystem {
public:
    bool exists(const std::string& path) const override;
    td::core::Result<std::string> readText(const std::string& path) const override;
    td::core::Result<void> writeText(const std::string& path, const std::string& text) override;
};

}  // namespace td::persistence
