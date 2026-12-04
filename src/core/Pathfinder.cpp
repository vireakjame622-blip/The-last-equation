#include "core/Pathfinder.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <queue>

namespace eyes {

namespace {

struct QueueNode {
    int index = 0;
    float fScore = 0.0f;

    bool operator>(const QueueNode& other) const noexcept {
        return fScore > other.fScore;
    }
};

float Heuristic(Vec2i a, Vec2i b) noexcept {
    return static_cast<float>(std::abs(a.x - b.x) + std::abs(a.z - b.z));
}

} // namespace

std::vector<Vec2i> Pathfinder::FindGridPath(const WorldMap& map, Vec2i start, Vec2i goal) {
    if (!map.InBounds(start.x, start.z) || !map.InBounds(goal.x, goal.z)) {
        return {};
    }
    if (map.GetTile(start.x, start.z) == TileType::Wall ||
        map.GetTile(goal.x, goal.z) == TileType::Wall) {
        return {};
    }
    if (start == goal) {
        return {goal};
    }

    const int w = map.Width();
    const int h = map.Height();
    const int total = w * h;
    const auto toIdx = [w](int x, int z) noexcept { return z * w + x; };

    constexpr float kInf = std::numeric_limits<float>::infinity();
    std::vector<float> gScore(static_cast<std::size_t>(total), kInf);
    std::vector<int> cameFrom(static_cast<std::size_t>(total), -1);
    std::vector<bool> closed(static_cast<std::size_t>(total), false);

    const int startIdx = toIdx(start.x, start.z);
    const int goalIdx = toIdx(goal.x, goal.z);
    gScore[static_cast<std::size_t>(startIdx)] = 0.0f;

    std::priority_queue<QueueNode, std::vector<QueueNode>, std::greater<QueueNode>> open;
    open.push(QueueNode{startIdx, Heuristic(start, goal)});

    constexpr int kDx[4] = {1, -1, 0, 0};
    constexpr int kDz[4] = {0, 0, 1, -1};

    while (!open.empty()) {
        const QueueNode current = open.top();
        open.pop();

        if (current.index == goalIdx) {
            std::vector<Vec2i> path;
            for (int cur = goalIdx; cur != -1 && cur != startIdx; cur = cameFrom[static_cast<std::size_t>(cur)]) {
                path.push_back(Vec2i{cur % w, cur / w});
            }
            std::reverse(path.begin(), path.end());
            return path;
        }

        if (closed[static_cast<std::size_t>(current.index)]) {
            continue;
        }
        closed[static_cast<std::size_t>(current.index)] = true;

        const int cx = current.index % w;
        const int cz = current.index / w;

        for (int dir = 0; dir < 4; ++dir) {
            const int nx = cx + kDx[dir];
            const int nz = cz + kDz[dir];
            if (!map.InBounds(nx, nz)) {
                continue;
            }
            const TileType tile = map.GetTile(nx, nz);
            if (tile == TileType::Wall) {
                continue;
            }

            const int nIdx = toIdx(nx, nz);
            if (closed[static_cast<std::size_t>(nIdx)]) {
                continue;
            }

            // Slightly penalize closed doors so Krasue prefers open routes when available.
            float stepCost = 1.0f;
            if (tile == TileType::Door) {
                const DoorState* door = map.FindDoorAtCell(Vec2i{nx, nz});
                if (door != nullptr && !door->isOpen) {
                    stepCost = 2.2f;
                }
            }

            const float tentativeG = gScore[static_cast<std::size_t>(current.index)] + stepCost;
            if (tentativeG < gScore[static_cast<std::size_t>(nIdx)]) {
                cameFrom[static_cast<std::size_t>(nIdx)] = current.index;
                gScore[static_cast<std::size_t>(nIdx)] = tentativeG;
                const float f = tentativeG + Heuristic(Vec2i{nx, nz}, goal);
                open.push(QueueNode{nIdx, f});
            }
        }
    }

    return {};
}

std::vector<Vec2f> Pathfinder::FindWorldPath(const WorldMap& map, Vec2f startWorld, Vec2f goalWorld) {
    const Vec2i startCell = map.WorldToCell(startWorld);
    const Vec2i goalCell = map.WorldToCell(goalWorld);
    const std::vector<Vec2i> gridPath = FindGridPath(map, startCell, goalCell);

    std::vector<Vec2f> result;
    result.reserve(gridPath.size());
    for (const Vec2i& cell : gridPath) {
        result.push_back(map.CellToWorldCenter(cell));
    }
    return result;
}

} // namespace eyes

