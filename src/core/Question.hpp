#pragma once

#include <array>
#include <cstdint>
#include <string>

namespace tle {

/// Represents a single mathematics challenge with 3 randomized door answers.
struct Question {
    int stage = 1;                        // 1..10
    std::string prompt;                   // e.g. "8 x 7 = ?"
    std::string correctAnswer;            // e.g. "56" or "3/4"
    std::array<std::string, 3> choices{}; // 3 distinct choices
    int correctIndex = 0;                 // 0 (Door A), 1 (Door B), or 2 (Door C)
};

/// Abstract interface for question providers (polymorphism).
class QuestionSource {
public:
    virtual ~QuestionSource() = default;
    virtual Question GetQuestionForStage(int stage) = 0;
};

/// Procedural 10-stage mathematics generator used as fallback or standalone source.
class ProceduralQuestionSource final : public QuestionSource {
public:
    static constexpr int kTotalStages = 10;

    void Seed(std::uint32_t seed) noexcept;
    Question GetQuestionForStage(int stage) override;

private:
    std::uint32_t rng_ = 0x9E3779B9u;

    std::uint32_t NextRandom() noexcept;
    int RandomRange(int minVal, int maxVal) noexcept;
};

} // namespace tle
