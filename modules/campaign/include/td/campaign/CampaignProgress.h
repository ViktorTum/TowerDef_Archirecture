#pragma once
#include <set>
#include <string>

namespace td::campaign {

class CampaignProgress {
public:
    void markCompleted(const std::string& nodeId);
    bool isCompleted(const std::string& nodeId) const;
    std::size_t completedCount() const { return completedNodes_.size(); }
    const std::set<std::string>& completedNodes() const { return completedNodes_; }

private:
    std::set<std::string> completedNodes_;
};

}
