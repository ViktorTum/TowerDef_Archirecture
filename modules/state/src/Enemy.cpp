#include "td/state/Enemy.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include "td/spatial/HexLayout.h"

namespace td::state {

using td::core::HexCoord;
using td::core::Scalar;
using td::core::Vec2;

Enemy::Enemy(int id, td::defs::EnemyId typeId, Scalar maxHealth, std::vector<HexCoord> route)
    : id_(id),
      typeId_(std::move(typeId)),
      health_(maxHealth),
      maxHealth_(maxHealth),
      route_(std::move(route)),
      progress_(0) {
    if (route_.empty()) throw std::invalid_argument("Enemy: route must not be empty");
}

void Enemy::takeDamage(Scalar amount) {
    if (amount > 0) health_ -= amount;
}

void Enemy::advance(Scalar distance) {
    if (!(distance > 0)) return;
    const Scalar last = static_cast<Scalar>(route_.size() - 1);
    progress_ = std::min(last, progress_ + distance);
}

bool Enemy::reachedGoal() const { return progress_ >= static_cast<Scalar>(route_.size() - 1); }

HexCoord Enemy::currentCell() const {
    const std::size_t index = static_cast<std::size_t>(std::floor(progress_));
    return route_[std::min(index, route_.size() - 1)];
}

Vec2 Enemy::position() const {
    const std::size_t index = std::min(static_cast<std::size_t>(std::floor(progress_)), route_.size() - 1);
    const Vec2 from = td::spatial::HexLayout::toPlane(route_[index]);
    if (index + 1 >= route_.size()) return from;
    const Vec2 to = td::spatial::HexLayout::toPlane(route_[index + 1]);
    const Scalar t = progress_ - static_cast<Scalar>(index);
    return from + (to - from) * t;
}

}  // namespace td::state
