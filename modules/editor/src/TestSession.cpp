#include "td/editor/TestSession.h"

#include "td/core/Diagnostic.h"

namespace td::editor {

td::core::Result<void> TestSession::start(const td::defs::GameProject& project, const std::string& levelId,
                                          const td::mechanics::MechanicRegistry& mechanics) {
    const auto id = td::defs::LevelId::tryParse(levelId);
    if (!id.isOk()) return td::core::Result<void>::failure(id.error());
    const auto engine = td::engine::SimulationEngine::create(project, id.value(), mechanics);
    if (!engine.isOk()) return td::core::Result<void>::failure(engine.error());
    session_ = std::make_shared<td::campaign::LevelSession>(levelId, engine.value());
    return td::core::Result<void>::success();
}

void TestSession::advance(td::core::Scalar deltaSeconds) {
    if (session_) session_->advance(deltaSeconds);
}

void TestSession::submit(std::shared_ptr<const td::commands::Command> command) {
    if (session_) session_->submit(std::move(command));
}

td::core::Result<td::state::RenderSnapshot> TestSession::getSnapshot() const {
    if (!session_)
        return td::core::Result<td::state::RenderSnapshot>::failure(
            td::core::Diagnostic::error("notStarted", "", "the test session has not been started"));
    return td::core::Result<td::state::RenderSnapshot>::success(
        td::state::RenderSnapshot::from(session_->getState()));
}

}
