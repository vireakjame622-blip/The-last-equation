#pragma once

#include "core/MathTypes.hpp"

#include <string>

namespace tle {

/// Physical 3D door in a challenge room with A/B/C label, answer text, and swing animation.
class Door {
public:
    static constexpr float kDoorWidth = 1.6f;
    static constexpr float kDoorHeight = 2.6f;

    Door() = default;
    Door(int stageIndex, int optionIndex, Vec3f center, std::string answerText, bool isCorrect);

    void Update(float dt) noexcept;
    void Open() noexcept;
    void Close(bool slam = false) noexcept;
    void SetLocked(bool locked) noexcept { isLocked_ = locked; }

    int StageIndex() const noexcept { return stageIndex_; }
    int OptionIndex() const noexcept { return optionIndex_; }
    char Label() const noexcept { return static_cast<char>('A' + optionIndex_); }
    Vec3f Center() const noexcept { return center_; }
    const std::string& AnswerText() const noexcept { return answerText_; }
    bool IsCorrect() const noexcept { return isCorrect_; }
    bool IsOpen() const noexcept { return isOpen_; }
    bool IsLocked() const noexcept { return isLocked_; }
    float OpenRatio() const noexcept { return openRatio_; }
    bool IsBlockingMovement() const noexcept { return openRatio_ < 0.72f; }

    AABB2D ClosedCollider() const noexcept;
    AABB2D EntryTriggerZone() const noexcept;

private:
    int stageIndex_ = 0;
    int optionIndex_ = 0;
    Vec3f center_{};
    std::string answerText_;
    bool isCorrect_ = false;
    bool isOpen_ = false;
    bool isLocked_ = false;
    bool slamming_ = false;
    float openRatio_ = 0.0f;
};

} // namespace tle
