#pragma once
#include <memory>

#include "td/campaign/LevelSession.h"
#include "td/state/RenderSnapshot.h"

namespace td::editor {

class TestSession {
public:

    td::core::Result<void> start(const td::defs::GameProject& project, const std::string& levelId,
                                 const td::mechanics::MechanicRegistry& mechanics);

    bool isRunning() const { return session_ != nullptr; }
    void advance(td::core::Scalar deltaSeconds);
    void submit(std::shared_ptr<const td::commands::Command> command);

    td::core::Result<td::state::RenderSnapshot> getSnapshot() const;

private:
    std::shared_ptr<td::campaign::LevelSession> session_;
};

}
