#include "core/WorldMap.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>

namespace eyes {

bool WorldMap::LoadFromFile(const std::string& filePath) {
    std::ifstream file(filePath);
    if (!file.is_open()) {
        return false;
    }

    std::vector<std::string> lines;
    std::string line;
    while (std::getline(file, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (!line.empty()) {
            lines.push_back(line);
        }
    }
    return LoadFromLines(lines);
}

bool WorldMap::LoadFromLines(const std::vector<std::string>& lines) {
    if (lines.empty()) {
        return false;
    }

    int maxCols = 0;
    for (const auto& row : lines) {
        maxCols = std::max(maxCols, static_cast<int>(row.size()));
    }
    if (maxCols <= 0) {
        return false;
    }

    width_ = maxCols;
    height_ = static_cast<int>(lines.size());
    tiles_.assign(static_cast<std::size_t>(width_ * height_), TileType::Empty);
    doors_.clear();
    waypoints_.clear();
    collectibles_.clear();

    bool foundPlayer = false;
    bool foundMonster = false;

    for (int z = 0; z < height_; ++z) {
        const std::string& row = lines[static_cast<std::size_t>(z)];
        for (int x = 0; x < width_; ++x) {
            const char ch = (x < static_cast<int>(row.size())) ? row[static_cast<std::size_t>(x)] : '#';
            const std::size_t idx = static_cast<std::size_t>(z * width_ + x);
            const Vec2i cell{x, z};
            const Vec2f center = CellToWorldCenter(cell);

            switch (ch) {
                case '#':
                    tiles_[idx] = TileType::Wall;
                    break;
                case 'D':
                    tiles_[idx] = TileType::Door;
                    doors_.push_back(DoorState{cell, false, true, 0.0f});
                    break;
                case 'P':
                    tiles_[idx] = TileType::Exit;
                    exitCell_ = cell;
                    playerSpawn_ = center;
                    foundPlayer = true;
                    break;
                case 'M':
                    tiles_[idx] = TileType::Empty;
                    monsterSpawn_ = center;
                    foundMonster = true;
                    break;
                case 'B':
                    tiles_[idx] = TileType::Empty;
                    collectibles_.push_back(CollectibleSpawn{
                        CollectibleSpawn::Kind::MoneyBag,
                        Vec3f{center.x, 0.75f, center.z},
                        cell,
                        false
                    });
                    break;
                case 'E':
                    tiles_[idx] = TileType::Empty;
                    collectibles_.push_back(CollectibleSpawn{
                        CollectibleSpawn::Kind::EyeRune,
                        Vec3f{center.x, 1.35f, center.z},
                        cell,
                        false
                    });
                    break;
                case 'W':
                    tiles_[idx] = TileType::Empty;
                    waypoints_.push_back(cell);
                    break;
                default:
                    tiles_[idx] = TileType::Empty;
                    break;
            }
        }
    }

    if (!foundPlayer) {
        playerSpawn_ = CellToWorldCenter(Vec2i{1, 1});
        exitCell_ = Vec2i{1, 1};
    }
    if (!foundMonster) {
        monsterSpawn_ = CellToWorldCenter(Vec2i{width_ - 2, 1});
    }
    if (waypoints_.empty()) {
        waypoints_.push_back(WorldToCell(monsterSpawn_));
    }

    ComputeDoorOrientations();
    return true;
}

void WorldMap::ComputeDoorOrientations() noexcept {
    for (auto& door : doors_) {
        const bool northWall = (GetTile(door.cell.x, door.cell.z - 1) == TileType::Wall);
        const bool southWall = (GetTile(door.cell.x, door.cell.z + 1) == TileType::Wall);
        // Walls to the north and south mean the corridor runs east-west, so the door spans north-south.
        door.horizontalAxis = !(northWall && southWall);
    }
}

bool WorldMap::InBounds(int x, int z) const noexcept {
    return x >= 0 && x < width_ && z >= 0 && z < height_;
}

TileType WorldMap::GetTile(int x, int z) const noexcept {
    if (!InBounds(x, z)) {
        return TileType::Wall;
    }
    return tiles_[static_cast<std::size_t>(z * width_ + x)];
}

int WorldMap::FindDoorIndex(Vec2i cell) const noexcept {
    for (std::size_t i = 0; i < doors_.size(); ++i) {
        if (doors_[i].cell == cell) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

bool WorldMap::IsSolidForMovement(int x, int z) const noexcept {
    const TileType t = GetTile(x, z);
    if (t == TileType::Wall) {
        return true;
    }
    if (t == TileType::Door) {
        const int idx = FindDoorIndex(Vec2i{x, z});
        return idx >= 0 && !doors_[static_cast<std::size_t>(idx)].isOpen &&
               doors_[static_cast<std::size_t>(idx)].openRatio < 0.7f;
    }
    return false;
}

bool WorldMap::BlocksVision(int x, int z) const noexcept {
    const TileType t = GetTile(x, z);
    if (t == TileType::Wall) {
        return true;
    }
    if (t == TileType::Door) {
        const int idx = FindDoorIndex(Vec2i{x, z});
        return idx >= 0 && doors_[static_cast<std::size_t>(idx)].openRatio < 0.5f;
    }
    return false;
}

Vec2i WorldMap::WorldToCell(Vec2f worldPos) const noexcept {
    return Vec2i{
        static_cast<int>(std::floor(worldPos.x / kTileSize)),
        static_cast<int>(std::floor(worldPos.z / kTileSize))
    };
}

Vec2f WorldMap::CellToWorldCenter(Vec2i cell) const noexcept {
    return Vec2f{
        (static_cast<float>(cell.x) + 0.5f) * kTileSize,
        (static_cast<float>(cell.z) + 0.5f) * kTileSize
    };
}

void WorldMap::ResolveCircleCollisions(float& x, float& z, float radius) const noexcept {
    for (int pass = 0; pass < 2; ++pass) {
        const Vec2i centerCell = WorldToCell(Vec2f{x, z});
        for (int gz = centerCell.z - 1; gz <= centerCell.z + 1; ++gz) {
            for (int gx = centerCell.x - 1; gx <= centerCell.x + 1; ++gx) {
                if (!IsSolidForMovement(gx, gz)) {
                    continue;
                }

                const float minX = static_cast<float>(gx) * kTileSize;
                const float maxX = minX + kTileSize;
                const float minZ = static_cast<float>(gz) * kTileSize;
                const float maxZ = minZ + kTileSize;

                const float closestX = Clamp(x, minX, maxX);
                const float closestZ = Clamp(z, minZ, maxZ);
                const float dx = x - closestX;
                const float dz = z - closestZ;
                const float distSq = dx * dx + dz * dz;

                if (distSq >= radius * radius) {
                    continue;
                }

                if (distSq > 1e-6f) {
                    const float dist = std::sqrt(distSq);
                    const float push = radius - dist;
                    x += (dx / dist) * push;
                    z += (dz / dist) * push;
                } else {
                    // Fallback when circle center lies inside the solid tile bounds.
                    const float penLeft = x - minX;
                    const float penRight = maxX - x;
                    const float penTop = z - minZ;
                    const float penBottom = maxZ - z;
                    const float minPen = std::min({penLeft, penRight, penTop, penBottom});
                    if (minPen == penLeft) x = minX - radius;
                    else if (minPen == penRight) x = maxX + radius;
                    else if (minPen == penTop) z = minZ - radius;
                    else z = maxZ + radius;
                }
            }
        }
    }
}

bool WorldMap::HasLineOfSight(Vec2f from, Vec2f to) const noexcept {
    // Amanatides-Woo 2D grid DDA traversal prevents skipping thin wall corners.
    const Vec2i startCell = WorldToCell(from);
    const Vec2i endCell = WorldToCell(to);
    if (BlocksVision(startCell.x, startCell.z) || BlocksVision(endCell.x, endCell.z)) {
        return false;
    }
    if (startCell == endCell) {
        return true;
    }

    const float dx = to.x - from.x;
    const float dz = to.z - from.z;
    const float dist = std::sqrt(dx * dx + dz * dz);
    if (dist < 1e-5f) {
        return true;
    }

    const float dirX = dx / dist;
    const float dirZ = dz / dist;
    const int stepX = (dirX > 0.0f) ? 1 : (dirX < 0.0f ? -1 : 0);
    const int stepZ = (dirZ > 0.0f) ? 1 : (dirZ < 0.0f ? -1 : 0);

    const float tDeltaX = (stepX != 0) ? (kTileSize / std::abs(dirX)) : 1e30f;
    const float tDeltaZ = (stepZ != 0) ? (kTileSize / std::abs(dirZ)) : 1e30f;

    float tMaxX = 1e30f;
    if (stepX > 0) {
        tMaxX = ((static_cast<float>(startCell.x + 1) * kTileSize) - from.x) / dirX;
    } else if (stepX < 0) {
        tMaxX = ((static_cast<float>(startCell.x) * kTileSize) - from.x) / dirX;
    }

    float tMaxZ = 1e30f;
    if (stepZ > 0) {
        tMaxZ = ((static_cast<float>(startCell.z + 1) * kTileSize) - from.z) / dirZ;
    } else if (stepZ < 0) {
        tMaxZ = ((static_cast<float>(startCell.z) * kTileSize) - from.z) / dirZ;
    }

    int cx = startCell.x;
    int cz = startCell.z;
    const int maxSteps = width_ * height_ + 4;

    for (int i = 0; i < maxSteps; ++i) {
        if (cx == endCell.x && cz == endCell.z) {
            return true;
        }
        if (tMaxX < tMaxZ) {
            if (tMaxX > dist) return true;
            cx += stepX;
            tMaxX += tDeltaX;
        } else {
            if (tMaxZ > dist) return true;
            cz += stepZ;
            tMaxZ += tDeltaZ;
        }
        if (BlocksVision(cx, cz)) {
            return false;
        }
    }
    return false;
}

void WorldMap::UpdateDoors(float dt) noexcept {
    constexpr float kDoorAnimSpeed = 4.5f;
    for (auto& door : doors_) {
        const float target = door.isOpen ? 1.0f : 0.0f;
        if (door.openRatio < target) {
            door.openRatio = std::min(target, door.openRatio + dt * kDoorAnimSpeed);
        } else if (door.openRatio > target) {
            door.openRatio = std::max(target, door.openRatio - dt * kDoorAnimSpeed);
        }
    }
}

bool WorldMap::ToggleDoorAtCell(Vec2i cell, Vec2f playerPos, Vec2f monsterPos, bool& outNowOpen) noexcept {
    const int idx = FindDoorIndex(cell);
    if (idx < 0) {
        return false;
    }
    DoorState& door = doors_[static_cast<std::size_t>(idx)];
    if (door.isOpen) {
        // Prevent trapping the player or monster inside a closing door tile.
        if (WorldToCell(playerPos) == cell || WorldToCell(monsterPos) == cell) {
            return false;
        }
    }
    door.isOpen = !door.isOpen;
    outNowOpen = door.isOpen;
    return true;
}

bool WorldMap::OpenDoorAtCell(Vec2i cell) noexcept {
    const int idx = FindDoorIndex(cell);
    if (idx < 0) {
        return false;
    }
    DoorState& door = doors_[static_cast<std::size_t>(idx)];
    if (door.isOpen) {
        return false;
    }
    door.isOpen = true;
    return true;
}

bool WorldMap::CloseDoorAtCell(Vec2i cell, Vec2f playerPos, Vec2f monsterPos) noexcept {
    const int idx = FindDoorIndex(cell);
    if (idx < 0) {
        return false;
    }
    if (WorldToCell(playerPos) == cell || WorldToCell(monsterPos) == cell) {
        return false;
    }
    DoorState& door = doors_[static_cast<std::size_t>(idx)];
    door.isOpen = false;
    return true;
}

const DoorState* WorldMap::FindDoorAtCell(Vec2i cell) const noexcept {
    const int idx = FindDoorIndex(cell);
    return (idx >= 0) ? &doors_[static_cast<std::size_t>(idx)] : nullptr;
}

} // namespace eyes

