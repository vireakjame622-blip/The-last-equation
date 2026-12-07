#include "core/Player.hpp"

#include <algorithm>
#include <cmath>

namespace tle {

void Player::Reset(Vec2f spawnPos, float yawRadians) noexcept {
    position_ = Vec3f{spawnPos.x, 0.0f, spawnPos.z};
    yaw_ = yawRadians;
    pitch_ = 0.0f;
    stamina_ = kMaxStamina;
    exhausted_ = false;
    sprinting_ = false;
    flashlightOn_ = true;
    bobPhase_ = 0.0f;
    stepTimer_ = 0.0f;
    stepPending_ = false;
}

void Player::Update(float dt) {
    (void)dt;
}

void Player::UpdateWithInput(const PlayerInput& input, const std::vector<AABB2D>& colliders,
                             float dt, bool lockMovement) noexcept {
    constexpr float kMaxPitch = 1.32f;
    yaw_ = NormalizeAngle(yaw_ + input.lookDeltaX);
    pitch_ = Clamp(pitch_ - input.lookDeltaY, -kMaxPitch, kMaxPitch);

    if (input.toggleFlashlight) {
        flashlightOn_ = !flashlightOn_;
    }

    if (lockMovement) {
        sprinting_ = false;
        return;
    }

    const float sinY = std::sin(yaw_);
    const float cosY = std::cos(yaw_);
    // Yaw = 0 faces -Z (North).
    const Vec2f forward{sinY, -cosY};
    const Vec2f right{cosY, sinY};

    float moveX = forward.x * input.moveForward + right.x * input.moveRight;
    float moveZ = forward.z * input.moveForward + right.z * input.moveRight;
    const float lenSq = moveX * moveX + moveZ * moveZ;
    const bool wantsMove = lenSq > 1e-4f;
    if (wantsMove) {
        const float invLen = 1.0f / std::sqrt(lenSq);
        moveX *= invLen;
        moveZ *= invLen;
    }

    if (input.sprint && wantsMove && !exhausted_ && stamina_ > 0.5f) {
        sprinting_ = true;
        stamina_ = std::max(0.0f, stamina_ - 24.0f * dt);
        if (stamina_ <= 0.01f) {
            exhausted_ = true;
            sprinting_ = false;
        }
    } else {
        sprinting_ = false;
        stamina_ = std::min(kMaxStamina, stamina_ + 16.0f * dt);
        if (exhausted_ && stamina_ >= 26.0f) {
            exhausted_ = false;
        }
    }

    const float speed = sprinting_ ? kSprintSpeed : kWalkSpeed;
    if (wantsMove) {
        position_.x += moveX * speed * dt;
        position_.z += moveZ * speed * dt;
        for (const AABB2D& box : colliders) {
            ResolveCircleVsAABB(position_.x, position_.z, kCollisionRadius, box);
        }

        const float bobSpeed = sprinting_ ? 13.0f : 8.5f;
        bobPhase_ += bobSpeed * dt;
        stepTimer_ += dt;
        const float stepInterval = sprinting_ ? 0.31f : 0.48f;
        if (stepTimer_ >= stepInterval) {
            stepTimer_ = 0.0f;
            stepPending_ = true;
        }
    } else {
        stepTimer_ = 0.2f;
    }
}

bool Player::ConsumeFootstepTrigger() noexcept {
    const bool had = stepPending_;
    stepPending_ = false;
    return had;
}

Vec3f Player::EyePosition() const noexcept {
    const float bobOffset = std::sin(bobPhase_) * (sprinting_ ? 0.055f : 0.032f);
    return Vec3f{position_.x, kEyeHeight + bobOffset, position_.z};
}

Vec3f Player::LookDirection() const noexcept {
    const float cosP = std::cos(pitch_);
    return Vec3f{
        std::sin(yaw_) * cosP,
        std::sin(pitch_),
        -std::cos(yaw_) * cosP
    };
}

} // namespace tle
