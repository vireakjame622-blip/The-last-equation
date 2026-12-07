#pragma once

#include <algorithm>
#include <cmath>

namespace tle {

struct Vec2f {
    float x = 0.0f;
    float z = 0.0f;
};

struct Vec3f {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

struct AABB2D {
    float minX = 0.0f;
    float maxX = 0.0f;
    float minZ = 0.0f;
    float maxZ = 0.0f;

    bool Contains(float x, float z) const noexcept {
        return x >= minX && x <= maxX && z >= minZ && z <= maxZ;
    }
};

inline float Clamp(float value, float minVal, float maxVal) noexcept {
    return std::max(minVal, std::min(value, maxVal));
}

inline float Lerp(float a, float b, float t) noexcept {
    return a + (b - a) * Clamp(t, 0.0f, 1.0f);
}

inline float DistanceSq2D(Vec2f a, Vec2f b) noexcept {
    const float dx = a.x - b.x;
    const float dz = a.z - b.z;
    return dx * dx + dz * dz;
}

inline float Distance2D(Vec2f a, Vec2f b) noexcept {
    return std::sqrt(DistanceSq2D(a, b));
}

inline float NormalizeAngle(float angle) noexcept {
    constexpr float kPi = 3.14159265358979323846f;
    constexpr float kTwoPi = 2.0f * kPi;
    while (angle > kPi) angle -= kTwoPi;
    while (angle < -kPi) angle += kTwoPi;
    return angle;
}

/// Pushes a 2D circle (x, z, radius) out of an axis-aligned box if overlapping.
inline void ResolveCircleVsAABB(float& x, float& z, float radius, const AABB2D& box) noexcept {
    const float closestX = Clamp(x, box.minX, box.maxX);
    const float closestZ = Clamp(z, box.minZ, box.maxZ);
    const float dx = x - closestX;
    const float dz = z - closestZ;
    const float distSq = dx * dx + dz * dz;
    if (distSq >= radius * radius) {
        return;
    }
    if (distSq > 1e-6f) {
        const float dist = std::sqrt(distSq);
        const float push = radius - dist;
        x += (dx / dist) * push;
        z += (dz / dist) * push;
    } else {
        // Center is inside box: push out along nearest edge.
        const float leftPen = x - box.minX;
        const float rightPen = box.maxX - x;
        const float topPen = z - box.minZ;
        const float botPen = box.maxZ - z;
        const float minPen = std::min({leftPen, rightPen, topPen, botPen});
        if (minPen == leftPen) x = box.minX - radius;
        else if (minPen == rightPen) x = box.maxX + radius;
        else if (minPen == topPen) z = box.minZ - radius;
        else z = box.maxZ + radius;
    }
}

} // namespace tle
