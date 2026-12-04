#pragma once

#include "core/MathTypes.hpp"
#include "core/WorldMap.hpp"

namespace eyes {

struct PlayerInput {
    float moveForward = 0.0f; // [-1, 1]
    float moveRight = 0.0f;   // [-1, 1]
    float lookDeltaX = 0.0f;  // radians
    float lookDeltaY = 0.0f;  // radians
    bool sprint = false;
    bool toggleFlashlight = false;
};

/// Handles first-person movement, stamina, flashlight toggle, head-bob, and wall collision.
class PlayerLogic {
public:
    static constexpr float kEyeHeight = 1.65f;
    static constexpr float kCollisionRadius = 0.48f;
    static constexpr float kWalkSpeed = 3.8f;
    static constexpr float kSprintSpeed = 6.3f;
    static constexpr float kMaxStamina = 100.0f;

    void Reset(Vec2f spawnPos, float initialYaw = 0.0f) noexcept;
    void Update(const PlayerInput& input, const WorldMap& map, float dt, bool movementLocked) noexcept;
    void ApplyStaminaPenalty(float amount) noexcept;

    Vec2f Position2D() const noexcept { return pos_; }
    Vec3f EyePosition() const noexcept;
    Vec3f LookDirection() const noexcept;
    Vec2f Forward2D() const noexcept;

    float Yaw() const noexcept { return yaw_; }
    float Pitch() const noexcept { return pitch_; }
    float Stamina() const noexcept { return stamina_; }
    bool IsExhausted() const noexcept { return exhausted_; }
    bool IsSprinting() const noexcept { return isSprinting_; }
    bool IsMoving() const noexcept { return isMoving_; }
    bool IsFlashlightOn() const noexcept { return flashlightOn_; }
    bool ConsumeFootstepTrigger() noexcept;

private:
    Vec2f pos_{};
    float yaw_ = 0.0f;
    float pitch_ = 0.0f;
    float stamina_ = kMaxStamina;
    bool exhausted_ = false;
    bool isSprinting_ = false;
    bool isMoving_ = false;
    bool flashlightOn_ = true;

    float headBobPhase_ = 0.0f;
    float stepAccum_ = 0.0f;
    bool footstepTriggered_ = false;
};

} // namespace eyes

