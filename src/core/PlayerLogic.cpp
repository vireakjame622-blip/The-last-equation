#include "core/PlayerLogic.hpp"

#include <cmath>

namespace eyes {

void PlayerLogic::Reset(Vec2f spawnPos, float initialYaw) noexcept {
    pos_ = spawnPos;
    yaw_ = NormalizeAngle(initialYaw);
    pitch_ = 0.0f;
    stamina_ = kMaxStamina;
    exhausted_ = false;
    isSprinting_ = false;
    isMoving_ = false;
    flashlightOn_ = true;
    headBobPhase_ = 0.0f;
    stepAccum_ = 0.0f;
    footstepTriggered_ = false;
}

void PlayerLogic::Update(const PlayerInput& input, const WorldMap& map, float dt, bool movementLocked) noexcept {
    if (input.toggleFlashlight) {
        flashlightOn_ = !flashlightOn_;
    }

    if (movementLocked) {
        isMoving_ = false;
        isSprinting_ = false;
        stamina_ = std::min(kMaxStamina, stamina_ + 14.0f * dt);
        return;
    }

    constexpr float kMaxPitch = 1.32f;
    yaw_ = NormalizeAngle(yaw_ + input.lookDeltaX);
    pitch_ = Clamp(pitch_ - input.lookDeltaY, -kMaxPitch, kMaxPitch);

    const Vec2f forward = Forward2D();
    const Vec2f right{std::cos(yaw_), std::sin(yaw_)};

    float moveX = forward.x * input.moveForward + right.x * input.moveRight;
    float moveZ = forward.z * input.moveForward + right.z * input.moveRight;
    const float moveLenSq = moveX * moveX + moveZ * moveZ;
    const bool wantsMove = moveLenSq > 1e-4f;

    if (wantsMove) {
        const float invLen = 1.0f / std::sqrt(moveLenSq);
        moveX *= invLen;
        moveZ *= invLen;
    }

    const bool canSprint = !exhausted_ && stamina_ > 1.0f;
    isSprinting_ = wantsMove && input.sprint && canSprint;

    if (isSprinting_) {
        stamina_ = std::max(0.0f, stamina_ - 28.0f * dt);
        if (stamina_ <= 0.0f) {
            exhausted_ = true;
        }
    } else {
        stamina_ = std::min(kMaxStamina, stamina_ + 16.0f * dt);
        if (exhausted_ && stamina_ >= 22.0f) {
            exhausted_ = false;
        }
    }

    isMoving_ = wantsMove;
    if (wantsMove) {
        const float speed = isSprinting_ ? kSprintSpeed : kWalkSpeed;
        // Sub-step axis resolution keeps high-speed movement from skipping narrow doorways.
        pos_.x += moveX * speed * dt;
        map.ResolveCircleCollisions(pos_.x, pos_.z, kCollisionRadius);

        pos_.z += moveZ * speed * dt;
        map.ResolveCircleCollisions(pos_.x, pos_.z, kCollisionRadius);

        const float bobFreq = isSprinting_ ? 13.0f : 8.5f;
        headBobPhase_ += bobFreq * dt;
        stepAccum_ += (isSprinting_ ? 2.85f : 1.85f) * dt;
        if (stepAccum_ >= 1.0f) {
            stepAccum_ -= 1.0f;
            footstepTriggered_ = true;
        }
    } else {
        headBobPhase_ = Lerp(headBobPhase_, 0.0f, std::min(1.0f, dt * 8.0f));
        stepAccum_ = 0.0f;
    }
}

Vec2f PlayerLogic::Forward2D() const noexcept {
    return Vec2f{std::sin(yaw_), -std::cos(yaw_)};
}

Vec3f PlayerLogic::LookDirection() const noexcept {
    const float cosPitch = std::cos(pitch_);
    return Vec3f{
        cosPitch * std::sin(yaw_),
        std::sin(pitch_),
        -cosPitch * std::cos(yaw_)
    };
}

Vec3f PlayerLogic::EyePosition() const noexcept {
    const float bobOffset = isMoving_ ? (std::sin(headBobPhase_) * (isSprinting_ ? 0.065f : 0.04f)) : 0.0f;
    return Vec3f{pos_.x, kEyeHeight + bobOffset, pos_.z};
}

bool PlayerLogic::ConsumeFootstepTrigger() noexcept {
    const bool triggered = footstepTriggered_;
    footstepTriggered_ = false;
    return triggered;
}

void PlayerLogic::ApplyStaminaPenalty(float amount) noexcept {
    stamina_ = std::max(0.0f, stamina_ - amount);
    if (stamina_ <= 0.0f) {
        exhausted_ = true;
    }
}

} // namespace eyes

