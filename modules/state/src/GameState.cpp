#include "td/state/GameState.h"

#include <cstring>

#include "td/core/Diagnostic.h"

namespace td::state {

std::string toString(Outcome outcome) {
    switch (outcome) {
        case Outcome::Running: return "running";
        case Outcome::Won: return "won";
        case Outcome::Lost: return "lost";
    }
    return "running";
}

GameState::GameState(td::defs::LevelId levelId, int startCoins, int lives, std::size_t waveGroups)
    : levelId_(std::move(levelId)),
      tick_(0),
      coins_(startCoins),
      lives_(lives),
      outcome_(Outcome::Running),
      nextEntityId_(1),
      spawned_(waveGroups, 0) {}

td::core::Result<void> GameState::spendCoins(int amount) {
    if (amount > coins_)
        return td::core::Result<void>::failure(td::core::Diagnostic::error(
            "notEnoughCoins", "coins",
            "need " + std::to_string(amount) + " coins, have " + std::to_string(coins_)));
    coins_ -= amount;
    return td::core::Result<void>::success();
}

bool GameState::isOccupied(td::core::HexCoord cell) const {
    for (const PlacedStructure& s : structures_)
        if (s.cell() == cell) return true;
    return false;
}

namespace {

class Fnv {
public:
    void add(std::uint64_t v) {
        for (int i = 0; i < 8; ++i) {
            hash_ ^= (v >> (8 * i)) & 0xff;
            hash_ *= 1099511628211ull;
        }
    }
    void addSigned(std::int64_t v) { add(static_cast<std::uint64_t>(v)); }
    void addScalar(double v) {
        std::uint64_t bits;
        std::memcpy(&bits, &v, sizeof bits);
        add(bits);
    }
    void addText(const std::string& s) {
        add(s.size());
        for (char c : s) add(static_cast<unsigned char>(c));
    }
    std::uint64_t value() const { return hash_; }

private:
    std::uint64_t hash_ = 14695981039346656037ull;
};
}

std::uint64_t GameState::hash() const {
    Fnv h;
    h.addText(levelId_.str());
    h.addSigned(tick_.value());
    h.addSigned(coins_);
    h.addSigned(lives_);
    h.addSigned(static_cast<int>(outcome_));
    h.addSigned(nextEntityId_);
    for (int n : spawned_) h.addSigned(n);
    h.add(enemies_.size());
    for (const Enemy& e : enemies_) {
        h.addSigned(e.id());
        h.addText(e.typeId().str());
        h.addScalar(e.health());
        h.addScalar(e.progress());
        h.addScalar(e.sideOffset());
        h.addScalar(e.sideTarget());
        h.addSigned(e.dodgeCooldown());
        h.addSigned(e.attackCooldown());
    }
    h.add(structures_.size());
    for (const PlacedStructure& s : structures_) {
        h.addSigned(s.id());
        h.addText(s.typeId().str());
        h.addSigned(s.cell().q());
        h.addSigned(s.cell().r());
        h.addSigned(s.cooldownTicksLeft());
        h.addScalar(s.facing());
        h.addScalar(s.health());
    }
    h.add(units_.size());
    for (const Unit& u : units_) {
        h.addSigned(u.id());
        h.addSigned(u.ownerId());
        h.addScalar(u.progress());
        h.addScalar(u.health());
        h.addSigned(u.attackCooldown());
    }
    h.add(projectiles_.size());
    for (const Projectile& p : projectiles_) {
        h.addSigned(p.id());
        h.addSigned(p.towerId());
        h.addSigned(p.targetId());
        h.addText(p.towerType().str());
        h.addScalar(p.position().x());
        h.addScalar(p.position().y());
        h.addScalar(p.velocity().x());
        h.addScalar(p.velocity().y());
        h.addSigned(p.ticksLeft());
    }
    return h.value();
}
}
