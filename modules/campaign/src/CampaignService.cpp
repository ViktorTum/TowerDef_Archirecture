#include "td/campaign/CampaignService.h"

#include <algorithm>

#include "td/core/Diagnostic.h"

namespace td::campaign {

using td::core::Diagnostic;
using td::core::Result;

CampaignService::CampaignService(td::defs::GameProject project, td::mechanics::MechanicRegistry mechanics)
    : project_(std::move(project)), mechanics_(std::move(mechanics)) {}

std::vector<std::string> CampaignService::nodes() const {
    std::vector<std::string> out;
    for (const auto& level : project_.levels()) out.push_back(level.first.str());
    return out;
}

bool CampaignService::isUnlocked(const std::string& nodeId) const {
    const std::vector<std::string> all = nodes();
    const auto it = std::find(all.begin(), all.end(), nodeId);
    if (it == all.end()) return false;
    if (it == all.begin()) return true;
    return progress_.isCompleted(*(it - 1));
}

Result<std::shared_ptr<LevelSession>> CampaignService::launch(const std::string& nodeId) const {
    using R = Result<std::shared_ptr<LevelSession>>;
    const auto id = td::defs::LevelId::tryParse(nodeId);
    if (!id.isOk()) return R::failure(id.error());
    if (project_.levels().find(id.value()) == nullptr)
        return R::failure(Diagnostic::error("unknownId", "levels." + nodeId, "no level \"" + nodeId + "\""));
    if (!isUnlocked(nodeId))
        return R::failure(Diagnostic::error("locked", "levels." + nodeId, "complete the previous level first"));

    const auto engine = td::engine::SimulationEngine::create(project_, id.value(), mechanics_);
    if (!engine.isOk()) return R::failure(engine.error());
    return R::success(std::make_shared<LevelSession>(nodeId, engine.value()));
}

void CampaignService::onLevelFinished(const std::string& nodeId, const std::string& result) {
    if (result != "won") return;
    const auto id = td::defs::LevelId::tryParse(nodeId);
    if (id.isOk() && project_.levels().contains(id.value())) progress_.markCompleted(nodeId);
}

}
