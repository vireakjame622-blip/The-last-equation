#include "core/Door.hpp"

#include <algorithm>

namespace tle {

Door::Door(int stageIndex, int optionIndex, Vec3f center, std::string answerText, bool isCorrect)
    : stageIndex_(stageIndex),
      optionIndex_(optionIndex),
      center_(center),
      answerText_(std::move(answerText)),
      isCorrect_(isCorrect) {}

void Door::Update(float dt) noexcept {
    const float target = isOpen_ ? 1.0f : 0.0f;
    const float speed = slamming_ ? 8.5f : 2.6f;
    if (openRatio_ < target) {
        openRatio_ = std::min(target, openRatio_ + speed * dt);
    } else if (openRatio_ > target) {
        openRatio_ = std::max(target, openRatio_ - speed * dt);
        if (openRatio_ <= 0.001f) {
            slamming_ = false;
        }
    }
}

void Door::Open() noexcept {
    if (!isLocked_) {
        isOpen_ = true;
        slamming_ = false;
    }
}

void Door::Close(bool slam) noexcept {
    isOpen_ = false;
    slamming_ = slam;
}

AABB2D Door::ClosedCollider() const noexcept {
    return AABB2D{
        center_.x - kDoorWidth * 0.5f,
        center_.x + kDoorWidth * 0.5f,
        center_.z - 0.18f,
        center_.z + 0.18f
    };
}

AABB2D Door::EntryTriggerZone() const noexcept {
    return AABB2D{
        center_.x - 1.15f,
        center_.x + 1.15f,
        center_.z - 3.0f,
        center_.z - 1.05f
    };
}

} // namespace tle
