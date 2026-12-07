#include "core/Ghost.hpp"

#include <cmath>

namespace tle {

void Ghost::Reset() noexcept {
    state_ = GhostState::Hidden;
    stateTimer_ = 0.0f;
    animPhase_ = 0.0f;
    position_ = Vec3f{0.0f, 0.0f, 0.0f};
    yaw_ = 0.0f;
}

void Ghost::ActivateInRoom(Vec3f spawnPos, Vec3f targetPlayerPos) noexcept {
    position_ = spawnPos;
    const float dx = targetPlayerPos.x - spawnPos.x;
    const float dz = targetPlayerPos.z - spawnPos.z;
    yaw_ = std::atan2(dx, -dz);
    state_ = GhostState::Appearing;
    stateTimer_ = 0.0f;
    animPhase_ = 0.0f;
}

void Ghost::Update(float dt) {
    animPhase_ += dt * 5.0f;
}

void Ghost::UpdateEncounter(Vec3f playerPos, float dt, bool& outStartedAttack, bool& outFinished) noexcept {
    outStartedAttack = false;
    outFinished = false;
    if (state_ == GhostState::Hidden || state_ == GhostState::Done) {
        return;
    }

    stateTimer_ += dt;
    animPhase_ += dt * (state_ == GhostState::Attacking ? 18.0f : 6.0f);

    const float dx = playerPos.x - position_.x;
    const float dz = playerPos.z - position_.z;
    const float dist = std::sqrt(dx * dx + dz * dz);
    if (dist > 1e-4f) {
        yaw_ = std::atan2(dx, -dz);
    }

    if (state_ == GhostState::Appearing) {
        if (stateTimer_ >= kAppearDuration) {
            state_ = GhostState::Approaching;
            stateTimer_ = 0.0f;
        }
    } else if (state_ == GhostState::Approaching) {
        if (dist > 0.95f) {
            const float step = std::min(dist - 0.95f, kApproachSpeed * dt);
            position_.x += (dx / dist) * step;
            position_.z += (dz / dist) * step;
        } else {
            state_ = GhostState::Attacking;
            stateTimer_ = 0.0f;
            outStartedAttack = true;
        }
    } else if (state_ == GhostState::Attacking) {
        // Hold just in front of the player during the jumpscare attack animation.
        if (dist > 0.72f) {
            position_.x = playerPos.x - (dx / dist) * 0.72f;
            position_.z = playerPos.z - (dz / dist) * 0.72f;
        }
        if (stateTimer_ >= kAttackDuration) {
            state_ = GhostState::Done;
            outFinished = true;
        }
    }
}

float Ghost::VisibilityAlpha() const noexcept {
    if (state_ == GhostState::Hidden) return 0.0f;
    if (state_ == GhostState::Appearing) return Clamp(stateTimer_ / kAppearDuration, 0.0f, 1.0f);
    return 1.0f;
}

} // namespace tle
