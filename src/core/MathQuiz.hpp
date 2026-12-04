#pragma once

#include <array>
#include <cstdint>
#include <string>

namespace eyes {

struct MathQuestion {
    int stage = 1;                  // 1..10
    std::string prompt;             // e.g. "7 * 6 = ?"
    int correctAnswer = 0;
    std::array<int, 3> choices{};   // Three distinct answers; exactly one equals correctAnswer
    int correctIndex = 0;           // 0, 1, or 2 (randomized)
};

/// Generates progressive 10-stage mathematics questions with 3 randomized distinct choices.
class MathQuiz {
public:
    static constexpr int kTotalStages = 10;

    void Seed(std::uint32_t seed) noexcept;
    MathQuestion GenerateForStage(int stage) noexcept;

private:
    std::uint32_t rng_ = 0x9E3779B9u;

    std::uint32_t NextRandom() noexcept;
    int RandomRange(int minVal, int maxVal) noexcept;
};

} // namespace eyes
