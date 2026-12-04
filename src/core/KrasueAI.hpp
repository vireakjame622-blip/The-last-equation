#pragma once

#include "core/MathTypes.hpp"
#include "core/WorldMap.hpp"

#include <cstdint>
#include <vector>

namespace eyes {

enum class MonsterState {
    Patrol = 0,
    Investigate,
    Chase,
    Search
};

struct MonsterStepEvents {
    bool spottedPlayer = false;
    bool openedDoor = false;
};

/// Finite-state-machine AI for Krasue: patrols via A*, investigates noises, and chases on sight.
class KrasueAI {
public:
    static constexpr float kPatrolSpeed = 2.65f;
    static constexpr float kInvestigateSpeed = 3.25f;
    static constexpr float kSearchSpeed = 3.45f;
    static constexpr float kChaseSpeed = 4.65f;
    static constexpr float kVisionRange = 17.5f;
    static constexpr float kCatchRadius = 1.08f;

    void Reset(Vec2f spawnPos) noexcept;
    MonsterStepEvents Update(WorldMap& map, Vec2f playerPos, float dt) noexcept;

    /// Alerts Krasue to sprint footsteps or door interaction within hearing radius.
    void NotifyNoise(Vec2f noisePos, float maxHearingRange) noexcept;

    Vec2f Position2D() const noexcept { return pos_; }
    Vec3f EyePosition() const noexcept;
    Vec3f LookDirection() const noexcept;
    float Yaw() const noexcept { return yaw_; }
    MonsterState State() const noexcept { return state_; }
    float ThreatLevel() const noexcept { return threatLevel_; }
    bool IsRunWarningActive() const noexcept { return runWarningActive_; }
    bool IsPlayerCaught(const WorldMap& map, Vec2f playerPos) const noexcept;

private:
    Vec2f pos_{};
    float yaw_ = 0.0f;
    float hoverPhase_ = 0.0f;
    MonsterState state_ = MonsterState::Patrol;

    std::vector<Vec2f> currentPath_;
    std::size_t pathCursor_ = 0;
    float repathTimer_ = 0.0f;
    float stateTimer_ = 0.0f;
    Vec2f targetPos_{};

    float threatLevel_ = 0.0f;
    bool runWarningActive_ = false;
    std::uint32_t rngState_ = 0x5A17C0DEu;

    Vec2f PickNextPatrolTarget(const WorldMap& map) noexcept;
    bool CanSeePlayer(const WorldMap& map, Vec2f playerPos) const noexcept;
    void FollowPath(WorldMap& map, float speed, float dt, MonsterStepEvents& events) noexcept;
    std::uint32_t NextRandom() noexcept;
};

} // namespace eyes

