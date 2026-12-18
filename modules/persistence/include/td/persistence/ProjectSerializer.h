#pragma once
#include <string>

#include "td/core/Result.h"
#include "td/defs/GameProject.h"

namespace td::persistence {

class ProjectSerializer {
public:
    static std::string toJson(const td::defs::GameProject& project);
    static td::core::Result<td::defs::GameProject> parse(const std::string& text);
};

}
