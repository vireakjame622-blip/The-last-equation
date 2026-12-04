#include "core/KrasueAI.hpp"

#include "core/Pathfinder.hpp"

#include <cmath>

namespace eyes {

void KrasueAI::Reset(Vec2f spawnPos) noexcept {
    pos_ = spawnPos;
    yaw_ = 3.14159265f; // Start facing south into the mansion interior.
    hoverPhase_ = 0.0f;
    state_ = MonsterState::Patrol;
    currentPath_.clear();
    pathCursor_ = 0;
    repathTimer_ = 0.0f;
    stateTimer_ = 0.0f;
    targetPos_ = spawnPos;
    threatLevel_ = 0.0f;
    runWarningActive_ = false;
    rngState_ = 0x5A17C0DEu;
}

std::uint32_t KrasueAI::NextRandom() noexcept {
    // Simple xorshift32 keeps patrol deterministic in tests without <random> overhead.
    std::uint32_t x = rngState_;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rngState_ = x;
    return x;
}

Vec2f KrasueAI::PickNextPatrolTarget(const WorldMap& map) noexcept {
    const auto& waypoints = map.PatrolWaypoints();
    if (waypoints.empty()) {
        return map.MonsterSpawn();
    }

    const Vec2i currentCell = map.WorldToCell(pos_);
    for (int attempt = 0; attempt < 6; ++attempt) {
        const std::size_t idx = NextRandom() % waypoints.size();
        if (waypoints[idx] != currentCell || waypoints.size() == 1) {
            return map.CellToWorldCenter(waypoints[idx]);
        }
    }
    return map.CellToWorldCenter(waypoints[0]);
}

bool KrasueAI::CanSeePlayer(const WorldMap& map, Vec2f playerPos) const noexcept {
    const float dist = Distance2D(pos_, playerPos);
    if (dist > kVisionRange) {
        return false;
    }
    if (!map.HasLineOfSight(pos_, playerPos)) {
        return false;
    }
    // Instant awareness within close proximity so sneaking directly behind her feels fair.
    if (dist <= 2.3f) {
        return true;
    }

    const Vec2f toPlayer{(playerPos.x - pos_.x) / dist, (playerPos.z - pos_.z) / dist};
    const Vec2f facing{std::sin(yaw_), -std::cos(yaw_)};
    const float dot = facing.x * toPlayer.x + facing.z * toPlayer.z;
    constexpr float kCosHalfFov = 0.38f; // ~135 deg total vision cone
    return dot >= kCosHalfFov;
}

void KrasueAI::NotifyNoise(Vec2f noisePos, float maxHearingRange) noexcept {
    if (state_ == MonsterState::Chase) {
        return;
    }
    if (Distance2D(pos_, noisePos) <= maxHearingRange) {
        state_ = MonsterState::Investigate;
        targetPos_ = noisePos;
        stateTimer_ = 6.0f;
        repathTimer_ = 0.0f;
    }
}

MonsterStepEvents KrasueAI::Update(WorldMap& map, Vec2f playerPos, float dt) noexcept {
    MonsterStepEvents events{};
    hoverPhase_ += dt * 3.1f;
    repathTimer_ -= dt;
    if (stateTimer_ > 0.0f) {
        stateTimer_ -= dt;
    }

    const bool seesPlayer = CanSeePlayer(map, playerPos);

    if (seesPlayer) {
        if (state_ != MonsterState::Chase) {
            events.spottedPlayer = true;
        }
        state_ = MonsterState::Chase;
        targetPos_ = playerPos;
        stateTimer_ = 3.5f;
    } else if (state_ == MonsterState::Chase) {
        // Player broke line of sight: move to last-known position and search briefly.
        state_ = MonsterState::Search;
        stateTimer_ = 4.0f;
        repathTimer_ = 0.0f;
    } else if ((state_ == MonsterState::Search || state_ == MonsterState::Investigate) &&
               (stateTimer_ <= 0.0f || Distance2D(pos_, targetPos_) < 0.75f)) {
        state_ = MonsterState::Patrol;
        targetPos_ = PickNextPatrolTarget(map);
        repathTimer_ = 0.0f;
    } else if (state_ == MonsterState::Patrol &&
               (currentPath_.empty() || pathCursor_ >= currentPath_.size() || Distance2D(pos_, targetPos_) < 0.75f)) {
        targetPos_ = PickNextPatrolTarget(map);
        repathTimer_ = 0.0f;
    }

    if (repathTimer_ <= 0.0f) {
        currentPath_ = Pathfinder::FindWorldPath(map, pos_, targetPos_);
        pathCursor_ = 0;
        repathTimer_ = (state_ == MonsterState::Chase) ? 0.30f : 0.75f;
    }

    float moveSpeed = kPatrolSpeed;
    if (state_ == MonsterState::Chase) moveSpeed = kChaseSpeed;
    else if (state_ == MonsterState::Search) moveSpeed = kSearchSpeed;
    else if (state_ == MonsterState::Investigate) moveSpeed = kInvestigateSpeed;

    FollowPath(map, moveSpeed, dt, events);

    const float distToPlayer = Distance2D(pos_, playerPos);
    const float proximityThreat = Clamp(1.0f - (distToPlayer - 2.0f) / 11.5f, 0.0f, 1.0f);
    const float chaseBoost = (state_ == MonsterState::Chase) ? 0.35f : 0.0f;
    threatLevel_ = Clamp(proximityThreat + chaseBoost, 0.0f, 1.0f);
    runWarningActive_ = (state_ == MonsterState::Chase) || (distToPlayer < 7.5f);

    return events;
}

void KrasueAI::FollowPath(WorldMap& map, float speed, float dt, MonsterStepEvents& events) noexcept {
    // When chasing with direct line of sight, steer straight toward the player for smooth movement.
    Vec2f steerTarget = targetPos_;
    if (pathCursor_ < currentPath_.size()) {
        while (pathCursor_ < currentPath_.size() &&
               Distance2D(pos_, currentPath_[pathCursor_]) < 0.45f) {
            ++pathCursor_;
        }
        if (pathCursor_ < currentPath_.size()) {
            steerTarget = currentPath_[pathCursor_];
        }
    }

    const Vec2i targetCell = map.WorldToCell(steerTarget);
    if (map.GetTile(targetCell.x, targetCell.z) == TileType::Door &&
        Distance2D(pos_, steerTarget) < 2.2f) {
        if (map.OpenDoorAtCell(targetCell)) {
            events.openedDoor = true;
        }
    }

    const float dx = steerTarget.x - pos_.x;
    const float dz = steerTarget.z - pos_.z;
    const float dist = std::sqrt(dx * dx + dz * dz);
    if (dist < 1e-4f) {
        return;
    }

    const float dirX = dx / dist;
    const float dirZ = dz / dist;
    const float step = std::min(dist, speed * dt);
    pos_.x += dirX * step;
    pos_.z += dirZ * step;
    map.ResolveCircleCollisions(pos_.x, pos_.z, 0.42f);

    const float desiredYaw = std::atan2(dirX, -dirZ);
    yaw_ = LerpAngle(yaw_, desiredYaw, std::min(1.0f, dt * 8.5f));
}

Vec3f KrasueAI::EyePosition() const noexcept {
    return Vec3f{pos_.x, 1.62f + std::sin(hoverPhase_) * 0.14f, pos_.z};
}

Vec3f KrasueAI::LookDirection() const noexcept {
    return Vec3f{std::sin(yaw_), -0.05f, -std::cos(yaw_)};
}

bool KrasueAI::IsPlayerCaught(const WorldMap& map, Vec2f playerPos) const noexcept {
    return Distance2D(pos_, playerPos) <= kCatchRadius && map.HasLineOfSight(pos_, playerPos);
}

} // namespace eyes

