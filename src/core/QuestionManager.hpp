#pragma once

#include "core/MathQuiz.hpp"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace eyes {

/// Loads and validates stage questions from questions.txt with procedural fallback.
class QuestionManager final : public QuestionSource {
public:
    void Seed(std::uint32_t seed) noexcept;

    /// Loads pipe-delimited questions: stage|prompt|choice0|choice1|choice2|correctIndex
    /// Returns true if the file opened and at least one valid question was loaded.
    bool LoadFromFile(const std::string& filePath);

    /// Returns a question for `stage` (1..10) with its 3 answer positions randomized.
    MathQuestion GetQuestionForStage(int stage) override;

    int LoadedCount() const noexcept { return loadedCount_; }
    int InvalidLineCount() const noexcept { return invalidLineCount_; }
    bool HasLoadedQuestionsForStage(int stage) const noexcept;

private:
    std::array<std::vector<MathQuestion>, MathQuiz::kTotalStages> stagePools_{};
    MathQuiz fallbackQuiz_;
    std::uint32_t rng_ = 0xA5A55A5Au;
    int loadedCount_ = 0;
    int invalidLineCount_ = 0;

    std::uint32_t NextRandom() noexcept;
    void ShuffleChoices(MathQuestion& q) noexcept;
};

} // namespace eyes
