#pragma once

#include "core/Entity.hpp"
#include "core/MathTypes.hpp"

namespace tle {

enum class GhostState {
    Hidden = 0,
    Appearing,
    Approaching,
    Attacking,
    Done
};

/// Haunted-room ghost that remains invisible until the player enters an incorrect room.
class Ghost final : public Entity {
public:
    static constexpr float kAppearDuration = 0.45f;
    static constexpr float kApproachSpeed = 2.95f;
    static constexpr float kAttackDuration = 1.15f;

    void Reset() noexcept;
    void ActivateInRoom(Vec3f spawnPos, Vec3f targetPlayerPos) noexcept;
    void Update(float dt) override;
    void UpdateEncounter(Vec3f playerPos, float dt, bool& outStartedAttack, bool& outFinished) noexcept;

    GhostState State() const noexcept { return state_; }
    bool IsVisible() const noexcept { return state_ != GhostState::Hidden; }
    bool IsAttacking() const noexcept { return state_ == GhostState::Attacking; }
    float StateTimer() const noexcept { return stateTimer_; }
    float AnimPhase() const noexcept { return animPhase_; }
    float VisibilityAlpha() const noexcept;

private:
    GhostState state_ = GhostState::Hidden;
    float stateTimer_ = 0.0f;
    float animPhase_ = 0.0f;
};

} // namespace tle
