#pragma once

#include "core/Question.hpp"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace tle {

/// Loads and validates stage questions from questions.txt with procedural fallback.
class QuestionManager final : public QuestionSource {
public:
    void Seed(std::uint32_t seed) noexcept;
    bool LoadFromFile(const std::string& filePath);
    Question GetQuestionForStage(int stage) override;

    int LoadedCount() const noexcept { return loadedCount_; }
    int InvalidLineCount() const noexcept { return invalidLineCount_; }
    bool HasLoadedQuestionsForStage(int stage) const noexcept;

private:
    std::array<std::vector<Question>, ProceduralQuestionSource::kTotalStages> stagePools_{};
    ProceduralQuestionSource fallback_;
    std::uint32_t rng_ = 0xA5A55A5Au;
    int loadedCount_ = 0;
    int invalidLineCount_ = 0;

    std::uint32_t NextRandom() noexcept;
    void ShuffleChoices(Question& q) noexcept;
};

} // namespace tle
