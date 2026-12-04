#pragma once

#include <algorithm>
#include <cmath>

namespace eyes {

struct Vec2i {
    int x = 0;
    int z = 0;

    bool operator==(const Vec2i& other) const noexcept {
        return x == other.x && z == other.z;
    }
    bool operator!=(const Vec2i& other) const noexcept {
        return !(*this == other);
    }
};

struct Vec2f {
    float x = 0.0f;
    float z = 0.0f;
};

struct Vec3f {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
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

inline float Distance3D(Vec3f a, Vec3f b) noexcept {
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    const float dz = a.z - b.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

inline float NormalizeAngle(float angle) noexcept {
    constexpr float kPi = 3.14159265358979323846f;
    constexpr float kTwoPi = 2.0f * kPi;
    while (angle > kPi) angle -= kTwoPi;
    while (angle < -kPi) angle += kTwoPi;
    return angle;
}

inline float LerpAngle(float current, float target, float t) noexcept {
    const float diff = NormalizeAngle(target - current);
    return NormalizeAngle(current + diff * Clamp(t, 0.0f, 1.0f));
}

} // namespace eyes

