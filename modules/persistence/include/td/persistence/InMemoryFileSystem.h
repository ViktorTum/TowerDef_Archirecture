#pragma once
#include <map>

#include "td/persistence/IFileSystem.h"

namespace td::persistence {

class InMemoryFileSystem : public IFileSystem {
public:
    bool exists(const std::string& path) const override;
    td::core::Result<std::string> readText(const std::string& path) const override;
    td::core::Result<void> writeText(const std::string& path, const std::string& text) override;

private:
    std::map<std::string, std::string> files_;
};

}
