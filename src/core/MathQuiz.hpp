#pragma once

#include <array>
#include <cstdint>
#include <string>

namespace eyes {

/// Represents one mathematics challenge with 3 randomized door choices.
struct MathQuestion {
    int stage = 1;                        // 1..10
    std::string prompt;                   // e.g. "9 x 6 = ?"
    std::string correctAnswer;            // e.g. "54" or "3/4"
    std::array<std::string, 3> choices{}; // Three distinct answers; exactly one equals correctAnswer
    int correctIndex = 0;                 // 0, 1, or 2 (randomized)
};

/// Abstract interface for question providers (file-backed or procedural).
class QuestionSource {
public:
    virtual ~QuestionSource() = default;
    virtual MathQuestion GetQuestionForStage(int stage) = 0;
};

/// Procedural 10-stage mathematics generator with 3 randomized distinct choices.
class MathQuiz final : public QuestionSource {
public:
    static constexpr int kTotalStages = 10;

    void Seed(std::uint32_t seed) noexcept;
    MathQuestion GenerateForStage(int stage) noexcept;
    MathQuestion GetQuestionForStage(int stage) override { return GenerateForStage(stage); }

private:
    std::uint32_t rng_ = 0x9E3779B9u;

    std::uint32_t NextRandom() noexcept;
    int RandomRange(int minVal, int maxVal) noexcept;
};

} // namespace eyes
