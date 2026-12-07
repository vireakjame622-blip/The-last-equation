#pragma once

#include "core/Entity.hpp"
#include "core/MathTypes.hpp"

#include <vector>

namespace tle {

struct PlayerInput {
    float moveForward = 0.0f; // -1..+1
    float moveRight = 0.0f;   // -1..+1
    float lookDeltaX = 0.0f;  // radians
    float lookDeltaY = 0.0f;  // radians
    bool sprint = false;
    bool toggleFlashlight = false;
};

/// First-person player controller with smooth movement, stamina, flashlight, and AABB collision.
class Player final : public Entity {
public:
    static constexpr float kEyeHeight = 1.65f;
    static constexpr float kCollisionRadius = 0.36f;
    static constexpr float kWalkSpeed = 3.4f;
    static constexpr float kSprintSpeed = 5.4f;
    static constexpr float kMaxStamina = 100.0f;

    void Reset(Vec2f spawnPos, float yawRadians = 0.0f) noexcept;
    void Update(float dt) override;
    void UpdateWithInput(const PlayerInput& input, const std::vector<AABB2D>& colliders,
                         float dt, bool lockMovement = false) noexcept;

    bool ConsumeFootstepTrigger() noexcept;

    Vec3f EyePosition() const noexcept;
    Vec3f LookDirection() const noexcept;
    float Pitch() const noexcept { return pitch_; }
    float Stamina() const noexcept { return stamina_; }
    bool IsExhausted() const noexcept { return exhausted_; }
    bool IsSprinting() const noexcept { return sprinting_; }
    bool IsFlashlightOn() const noexcept { return flashlightOn_; }
    float HeadBobPhase() const noexcept { return bobPhase_; }

private:
    float pitch_ = 0.0f;
    float stamina_ = kMaxStamina;
    bool exhausted_ = false;
    bool sprinting_ = false;
    bool flashlightOn_ = true;
    float bobPhase_ = 0.0f;
    float stepTimer_ = 0.0f;
    bool stepPending_ = false;
};

} // namespace tle
