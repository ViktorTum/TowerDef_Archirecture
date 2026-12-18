#pragma once
#include <memory>
#include <string>

#include "td/campaign/CampaignService.h"
#include "td/state/RenderSnapshot.h"

namespace td::api {

class EngineApi {
public:
    EngineApi(td::defs::GameProject project, td::mechanics::MechanicRegistry mechanics);

    td::core::Result<void> startLevel(const std::string& nodeId);

    void submitCommand(std::shared_ptr<const td::commands::Command> command);
    void advance(td::core::Scalar deltaSeconds);

    td::core::Result<td::state::RenderSnapshot> getSnapshot() const;

    std::vector<td::core::Diagnostic> takeRejections();

    bool hasLevel() const { return session_ != nullptr; }
    const td::campaign::CampaignService& campaign() const { return campaign_; }

private:
    td::campaign::CampaignService campaign_;
    std::shared_ptr<td::campaign::LevelSession> session_;
    bool reported_ = false;
};

}
