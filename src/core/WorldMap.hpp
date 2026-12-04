#pragma once

#include "core/MathTypes.hpp"

#include <string>
#include <vector>

namespace eyes {

enum class TileType {
    Empty = 0,
    Wall,
    Door,
    Exit
};

struct DoorState {
    Vec2i cell{};
    bool isOpen = false;
    bool horizontalAxis = true; // True when door spans east-west between north/south open tiles.
    float openRatio = 0.0f;     // Smooth animation [0 = closed, 1 = open].
};

struct CollectibleSpawn {
    enum class Kind {
        MoneyBag,
        EyeRune
    };
    Kind kind = Kind::MoneyBag;
    Vec3f position{};
    Vec2i cell{};
    bool collected = false;
};

/// Holds the 2D grid layout of a mansion floor, door states, spawns, collision, and line-of-sight.
class WorldMap {
public:
    static constexpr float kTileSize = 3.0f;
    static constexpr float kWallHeight = 3.2f;

    bool LoadFromFile(const std::string& filePath);
    bool LoadFromLines(const std::vector<std::string>& lines);

    int Width() const noexcept { return width_; }
    int Height() const noexcept { return height_; }
    bool InBounds(int x, int z) const noexcept;

    TileType GetTile(int x, int z) const noexcept;
    bool IsSolidForMovement(int x, int z) const noexcept;
    bool BlocksVision(int x, int z) const noexcept;

    Vec2i WorldToCell(Vec2f worldPos) const noexcept;
    Vec2f CellToWorldCenter(Vec2i cell) const noexcept;

    /// Pushes a 2D circle out of nearby solid walls and closed doors for smooth wall sliding.
    void ResolveCircleCollisions(float& x, float& z, float radius) const noexcept;

    /// Returns true if an unobstructed line exists between two world XZ points.
    bool HasLineOfSight(Vec2f from, Vec2f to) const noexcept;

    /// Updates smooth door opening/closing animation each frame.
    void UpdateDoors(float dt) noexcept;

    /// Toggles door at cell if present; refuses closing when a blocking circle overlaps it.
    bool ToggleDoorAtCell(Vec2i cell, Vec2f playerPos, Vec2f monsterPos, bool& outNowOpen) noexcept;
    bool OpenDoorAtCell(Vec2i cell) noexcept;
    bool CloseDoorAtCell(Vec2i cell, Vec2f playerPos, Vec2f monsterPos) noexcept;
    const DoorState* FindDoorAtCell(Vec2i cell) const noexcept;

    const std::vector<DoorState>& Doors() const noexcept { return doors_; }
    const std::vector<Vec2i>& PatrolWaypoints() const noexcept { return waypoints_; }
    const std::vector<CollectibleSpawn>& InitialCollectibles() const noexcept { return collectibles_; }

    Vec2f PlayerSpawn() const noexcept { return playerSpawn_; }
    Vec2f MonsterSpawn() const noexcept { return monsterSpawn_; }
    Vec2i ExitCell() const noexcept { return exitCell_; }

private:
    int width_ = 0;
    int height_ = 0;
    std::vector<TileType> tiles_;
    std::vector<DoorState> doors_;
    std::vector<Vec2i> waypoints_;
    std::vector<CollectibleSpawn> collectibles_;

    Vec2f playerSpawn_{};
    Vec2f monsterSpawn_{};
    Vec2i exitCell_{};

    int FindDoorIndex(Vec2i cell) const noexcept;
    void ComputeDoorOrientations() noexcept;
};

} // namespace eyes

