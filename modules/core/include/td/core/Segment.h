#pragma once

#include "td/core/Circle.h"
#include "td/core/Vec2.h"

namespace td::core {

class Segment {
public:
    Segment(Vec2 from, Vec2 to) : from_(from), to_(to) {}

    Vec2 from() const { return from_; }
    Vec2 to() const { return to_; }

    Scalar length() const { return from_.distanceTo(to_); }

    Scalar projectionOf(Vec2 p) const {
        const Vec2 direction = to_ - from_;
        const Scalar lengthSquared = direction.lengthSquared();
        if (lengthSquared == 0)
            return 0;
        const Scalar t = (p - from_).dot(direction) / lengthSquared;
        if (t < 0)
            return 0;
        if (t > 1)
            return 1;
        return t;
    }

    Vec2 closestPointTo(Vec2 p) const {
        return from_ + (to_ - from_) * projectionOf(p);
    }

    Scalar distanceTo(Vec2 p) const {
        return closestPointTo(p).distanceTo(p);
    }

    bool intersects(const Circle& c) const {
        return c.contains(closestPointTo(c.center()));
    }

private:
    Vec2 from_;
    Vec2 to_;
};

}
