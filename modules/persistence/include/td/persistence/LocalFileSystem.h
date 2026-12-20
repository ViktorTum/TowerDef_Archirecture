#pragma once
#include "td/persistence/IFileSystem.h"

namespace td::persistence {

class LocalFileSystem : public IFileSystem {
public:
    bool exists(const std::string& path) const override;
    td::core::Result<std::string> readText(const std::string& path) const override;
    td::core::Result<void> writeText(const std::string& path, const std::string& text) override;
};

}
