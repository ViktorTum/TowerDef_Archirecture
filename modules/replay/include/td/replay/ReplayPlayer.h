#pragma once
#include <memory>

#include "td/engine/SimulationEngine.h"
#include "td/replay/ReplayRecord.h"

namespace td::replay {

class ReplayPlayer {
public:

    static td::core::Result<std::shared_ptr<ReplayPlayer>> create(
        const ReplayRecord& record, const td::defs::GameProject& project,
        const td::mechanics::MechanicRegistry& mechanics);

    void step();

    void seek(std::int64_t tick);

    bool verify() const;

    const td::state::GameState& getState() const { return engine_->getState(); }
    bool isFinished() const { return engine_->isFinished() || getState().getTick().value() >= record_.finalTick(); }

private:
    ReplayPlayer(ReplayRecord record, td::defs::GameProject project, td::mechanics::MechanicRegistry mechanics,
                 std::shared_ptr<td::engine::SimulationEngine> engine)
        : record_(std::move(record)),
          project_(std::move(project)),
          mechanics_(std::move(mechanics)),
          engine_(std::move(engine)) {}

    static void stepWith(td::engine::SimulationEngine& engine, const ReplayRecord& record);

    ReplayRecord record_;
    td::defs::GameProject project_;
    td::mechanics::MechanicRegistry mechanics_;
    std::shared_ptr<td::engine::SimulationEngine> engine_;
};

}
