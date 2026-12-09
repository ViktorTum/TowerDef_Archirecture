#include "td/persistence/LocalFileSystem.h"

#include <filesystem>
#include <fstream>
#include <sstream>

#include "td/core/Diagnostic.h"

namespace td::persistence {

namespace fs = std::filesystem;
using td::core::Diagnostic;

namespace {
fs::path toPath(const std::string& utf8) {
    return fs::u8path(utf8);
}
}  // namespace

bool LocalFileSystem::exists(const std::string& path) const {
    std::error_code ec;
    return fs::exists(toPath(path), ec);
}

td::core::Result<std::string> LocalFileSystem::readText(const std::string& path) const {
    std::ifstream in(toPath(path), std::ios::binary);
    if (!in)
        return td::core::Result<std::string>::failure(
            Diagnostic::error("cannotRead", path, "cannot open file for reading"));
    std::ostringstream buffer;
    buffer << in.rdbuf();
    return td::core::Result<std::string>::success(buffer.str());
}

td::core::Result<void> LocalFileSystem::writeText(const std::string& path, const std::string& text) {
    const fs::path target = toPath(path);
    std::error_code ec;
    if (target.has_parent_path()) fs::create_directories(target.parent_path(), ec);

    fs::path temp = target;
    temp += ".tmp";
    {
        std::ofstream out(temp, std::ios::binary | std::ios::trunc);
        if (!out)
            return td::core::Result<void>::failure(
                Diagnostic::error("cannotWrite", path, "cannot open file for writing"));
        out << text;
        out.flush();
        if (!out)
            return td::core::Result<void>::failure(
                Diagnostic::error("cannotWrite", path, "writing the file failed"));
    }
    fs::rename(temp, target, ec);
    if (ec) {
        // Some systems refuse to rename over an existing file.
        fs::remove(target, ec);
        ec.clear();
        fs::rename(temp, target, ec);
    }
    if (ec) {
        fs::remove(temp, ec);
        return td::core::Result<void>::failure(
            Diagnostic::error("cannotWrite", path, "cannot replace the file"));
    }
    return td::core::Result<void>::success();
}

}  // namespace td::persistence
