#pragma once

#include "core/MathTypes.hpp"

namespace tle {

/// Abstract base class for 3D actors in the world (Player, Ghost).
class Entity {
public:
    virtual ~Entity() = default;

    virtual void Update(float dt) = 0;

    Vec3f Position() const noexcept { return position_; }
    Vec2f Position2D() const noexcept { return Vec2f{position_.x, position_.z}; }
    float Yaw() const noexcept { return yaw_; }

protected:
    Vec3f position_{};
    float yaw_ = 0.0f;
};

} // namespace tle
