#include "td/api/EngineApi.h"

#include "td/core/Diagnostic.h"

namespace td::api {

EngineApi::EngineApi(td::defs::GameProject project, td::mechanics::MechanicRegistry mechanics)
    : campaign_(std::move(project), std::move(mechanics)) {}

td::core::Result<void> EngineApi::startLevel(const std::string& nodeId) {
    const auto launched = campaign_.launch(nodeId);
    if (!launched.isOk()) return td::core::Result<void>::failure(launched.error());
    session_ = launched.value();
    reported_ = false;
    return td::core::Result<void>::success();
}

void EngineApi::submitCommand(std::shared_ptr<const td::commands::Command> command) {
    if (session_) session_->submit(std::move(command));
}

void EngineApi::advance(td::core::Scalar deltaSeconds) {
    if (!session_) return;
    session_->advance(deltaSeconds);
    if (session_->isFinished() && !reported_) {
        campaign_.onLevelFinished(session_->nodeId(), session_->getResult());
        reported_ = true;
    }
}

td::core::Result<td::state::RenderSnapshot> EngineApi::getSnapshot() const {
    if (!session_)
        return td::core::Result<td::state::RenderSnapshot>::failure(
            td::core::Diagnostic::error("noLevel", "", "no level has been started"));
    return td::core::Result<td::state::RenderSnapshot>::success(
        td::state::RenderSnapshot::from(session_->getState()));
}

std::vector<td::core::Diagnostic> EngineApi::takeRejections() {
    return session_ ? session_->takeRejections() : std::vector<td::core::Diagnostic>();
}

}
