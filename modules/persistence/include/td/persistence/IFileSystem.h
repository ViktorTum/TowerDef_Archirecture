#pragma once
#include <string>

#include "td/core/Result.h"

namespace td::persistence {

// The only way the engine touches files. A test can use an in-memory
// implementation, the real game uses LocalFileSystem.
class IFileSystem {
public:
    virtual ~IFileSystem() = default;
    virtual bool exists(const std::string& path) const = 0;
    virtual td::core::Result<std::string> readText(const std::string& path) const = 0;
    virtual td::core::Result<void> writeText(const std::string& path, const std::string& text) = 0;
};

}  // namespace td::persistence
