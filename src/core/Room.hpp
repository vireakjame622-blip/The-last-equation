#pragma once

#include "core/MathTypes.hpp"

#include <vector>

namespace tle {

enum class RoomKind {
    Start = 0,
    Challenge,
    SafeCorridor,
    Haunted,
    Escape
};

/// Represents an architectural room or corridor segment with walls, floor bounds, and lanterns.
class Room {
public:
    Room() = default;
    Room(RoomKind kind, AABB2D floorBounds, bool darkRoom = false)
        : kind_(kind), floorBounds_(floorBounds), darkRoom_(darkRoom) {}

    void AddWall(float minX, float maxX, float minZ, float maxZ) {
        walls_.push_back(AABB2D{minX, maxX, minZ, maxZ});
    }

    void AddLantern(Vec3f pos) {
        lanterns_.push_back(pos);
    }

    RoomKind Kind() const noexcept { return kind_; }
    const AABB2D& FloorBounds() const noexcept { return floorBounds_; }
    bool IsDarkRoom() const noexcept { return darkRoom_; }
    const std::vector<AABB2D>& Walls() const noexcept { return walls_; }
    const std::vector<Vec3f>& Lanterns() const noexcept { return lanterns_; }

private:
    RoomKind kind_ = RoomKind::Start;
    AABB2D floorBounds_{};
    bool darkRoom_ = false;
    std::vector<AABB2D> walls_;
    std::vector<Vec3f> lanterns_;
};

} // namespace tle
