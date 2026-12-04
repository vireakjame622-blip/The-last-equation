#pragma once

#include "core/MathTypes.hpp"
#include "core/WorldMap.hpp"

#include <vector>

namespace eyes {

/// Computes shortest grid paths via 4-directional A* for Krasue navigation.
class Pathfinder {
public:
    static std::vector<Vec2f> FindWorldPath(const WorldMap& map, Vec2f startWorld, Vec2f goalWorld);
    static std::vector<Vec2i> FindGridPath(const WorldMap& map, Vec2i start, Vec2i goal);
};

} // namespace eyes

