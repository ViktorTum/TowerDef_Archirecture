#include "td/validation/LevelValidator.h"

#include <cmath>
#include <set>
#include <deque>

#include "td/core/Diagnostic.h"

namespace td::validation {

using td::core::Diagnostic;
using td::core::DiagnosticList;
using td::core::HexCoord;

namespace {
constexpr double kMinInterval = 0.05;
}

DiagnosticList LevelValidator::validate(const td::defs::LevelDefinition& level,
                                        const ValidationContext& ctx) const {
    DiagnosticList out;
    const std::string at = "levels." + level.id.str();

    const bool sizeOk = level.width >= 3 && level.width <= 32 && level.height >= 3 && level.height <= 32;
    if (!sizeOk)
        out.add(Diagnostic::error("outOfRange", at + ".size", "width and height must be 3..32"));

    if (level.road.size() < 2)
        out.add(Diagnostic::error("roadTooShort", at + ".road", "road needs at least 2 cells (spawn and goal)"));
    std::set<HexCoord> seen;
    for (std::size_t i = 0; i < level.road.size(); ++i) {
        const HexCoord cell = level.road[i];
        const std::string cellAt = at + ".road[" + std::to_string(i) + "]";
        if (sizeOk && !level.containsCell(cell))
            out.add(Diagnostic::error("outsideMap", cellAt, "cell is outside the map"));
        if (!seen.insert(cell).second)
            out.add(Diagnostic::error("duplicateCell", cellAt, "cell is used twice"));
    }

    if (sizeOk && !level.road.empty() && level.containsCell(level.road.front())) {
        std::deque<HexCoord> pending{level.road.front()};
        seen.erase(level.road.front());
        while (!pending.empty()) {
            const auto cell = pending.front();
            pending.pop_front();
            for (const auto next : cell.neighbors()) {
                if (level.containsCell(next) && seen.erase(next)) pending.push_back(next);
            }
        }
        for (std::size_t i = 1; i < level.road.size(); ++i) {
            if (seen.count(level.road[i]) && level.containsCell(level.road[i]))
                out.add(Diagnostic::error("notAdjacent", at + ".road[" + std::to_string(i) + "]",
                                          "cell is not adjacent to the connected road from spawn"));
        }
    }

    for (std::size_t i = 0; i < level.placed.size(); ++i) {
        if (ctx.project().structures().find(level.placed[i].structureId) == nullptr)
            out.add(Diagnostic::error("unknownStructure", at + ".placed[" + std::to_string(i) + "].id",
                                      "unknown structure \"" + level.placed[i].structureId.str() + "\""));
    }

    if (level.startCoins < 0)
        out.add(Diagnostic::error("outOfRange", at + ".startCoins", "startCoins must not be negative"));
    if (level.lives < 1)
        out.add(Diagnostic::error("outOfRange", at + ".lives", "lives must be at least 1"));

    if (level.waves.empty())
        out.add(Diagnostic::error("noWaves", at + ".waves", "at least one wave is required"));
    for (std::size_t i = 0; i < level.waves.size(); ++i) {
        const auto& w = level.waves[i];
        const std::string waveAt = at + ".waves[" + std::to_string(i) + "]";
        if (ctx.project().enemies().find(w.enemyId) == nullptr)
            out.add(Diagnostic::error("unknownEnemy", waveAt + ".enemy",
                                      "unknown enemy \"" + w.enemyId.str() + "\""));
        if (w.count < 1) out.add(Diagnostic::error("outOfRange", waveAt + ".count", "count must be at least 1"));
        if (!(std::isfinite(w.startAtSeconds) && w.startAtSeconds >= 0))
            out.add(Diagnostic::error("outOfRange", waveAt + ".startAt", "startAt must not be negative"));
        if (!(std::isfinite(w.intervalSeconds) && w.intervalSeconds >= kMinInterval - 1e-9))
            out.add(Diagnostic::error("outOfRange", waveAt + ".interval", "interval must be at least 0.05 s"));
    }
    return out;
}
}
