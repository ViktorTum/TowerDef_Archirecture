#pragma once
#include <memory>
#include <string>
#include <vector>

#include "td/campaign/CampaignProgress.h"
#include "td/campaign/LevelSession.h"

namespace td::campaign {

class CampaignService {
public:
    CampaignService(td::defs::GameProject project, td::mechanics::MechanicRegistry mechanics);

    std::vector<std::string> nodes() const;
    bool isUnlocked(const std::string& nodeId) const;

    td::core::Result<std::shared_ptr<LevelSession>> launch(const std::string& nodeId) const;

    void onLevelFinished(const std::string& nodeId, const std::string& result);

    const CampaignProgress& progress() const { return progress_; }
    const td::defs::GameProject& project() const { return project_; }

private:
    td::defs::GameProject project_;
    td::mechanics::MechanicRegistry mechanics_;
    CampaignProgress progress_;
};

}
