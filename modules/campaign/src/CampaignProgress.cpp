#include "td/campaign/CampaignProgress.h"

namespace td::campaign {

void CampaignProgress::markCompleted(const std::string& nodeId) { completedNodes_.insert(nodeId); }

bool CampaignProgress::isCompleted(const std::string& nodeId) const {
    return completedNodes_.count(nodeId) != 0;
}

}
