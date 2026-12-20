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
      progress_(0),
      sideOffset_(0),
      sideTarget_(0),
      dodgeCooldown_(0) {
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

Vec2 Enemy::roadPointAt(Scalar progress) const {
    const std::size_t index = std::min(static_cast<std::size_t>(std::floor(progress)), route_.size() - 1);
    const Vec2 from = td::spatial::HexLayout::toPlane(route_[index]);
    if (index + 1 >= route_.size()) return from;
    const Vec2 to = td::spatial::HexLayout::toPlane(route_[index + 1]);
    const Scalar t = progress - static_cast<Scalar>(index);
    return from + (to - from) * t;
}

Vec2 Enemy::directionAt(Scalar progress) const {
    if (route_.size() < 2) return Vec2(1, 0);
    const std::size_t index = std::min(static_cast<std::size_t>(std::floor(progress)), route_.size() - 2);
    const Vec2 from = td::spatial::HexLayout::toPlane(route_[index]);
    const Vec2 to = td::spatial::HexLayout::toPlane(route_[index + 1]);
    return (to - from).normalized();
}

Vec2 Enemy::position() const { return roadPointAt(progress_) + normal() * sideOffset_; }

Vec2 Enemy::positionAfter(Scalar distance) const {
    const Scalar last = static_cast<Scalar>(route_.size() - 1);
    const Scalar ahead = std::min(last, progress_ + std::max<Scalar>(0, distance));
    const Vec2 d = directionAt(ahead);
    return roadPointAt(ahead) + Vec2(-d.y(), d.x()) * sideOffset_;
}

Scalar Enemy::heading() const {
    const Vec2 d = directionAt(progress_);
    return std::atan2(d.y(), d.x());
}

Vec2 Enemy::normal() const {
    const Vec2 d = directionAt(progress_);
    return Vec2(-d.y(), d.x());
}

void Enemy::startDodge(Scalar side, int cooldownTicks) {
    sideTarget_ = side;
    dodgeCooldown_ = std::max(0, cooldownTicks);
}

namespace {

Scalar stepTowards(Scalar value, Scalar target, Scalar step) {
    if (std::abs(target - value) <= step) return target;
    return value < target ? value + step : value - step;
}

}

void Enemy::updateSide(Scalar rushStep, Scalar returnStep) {
    if (dodgeCooldown_ > 0) --dodgeCooldown_;
    if (sideTarget_ != 0) {
        sideOffset_ = stepTowards(sideOffset_, sideTarget_, rushStep);
        if (sideOffset_ == sideTarget_) sideTarget_ = 0;
    } else {
        sideOffset_ = stepTowards(sideOffset_, 0, returnStep);
    }
}

}
