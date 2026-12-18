#include "td/replay/ReplayRecord.h"

namespace td::replay {

std::vector<std::shared_ptr<const td::commands::Command>> ReplayRecord::commandsAt(std::int64_t tick) const {
    const auto it = commands_.find(tick);
    return it == commands_.end() ? std::vector<std::shared_ptr<const td::commands::Command>>() : it->second;
}

std::size_t ReplayRecord::commandCount() const {
    std::size_t n = 0;
    for (const auto& item : commands_) n += item.second.size();
    return n;
}

}
