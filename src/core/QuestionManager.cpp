#include "core/QuestionManager.hpp"

#include <algorithm>
#include <fstream>
#include <sstream>

namespace eyes {

namespace {

std::string Trim(const std::string& s) {
    const std::size_t first = s.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return "";
    }
    const std::size_t last = s.find_last_not_of(" \t\r\n");
    return s.substr(first, last - first + 1);
}

bool ParseIntStrict(const std::string& text, int& outVal) {
    if (text.empty()) {
        return false;
    }
    try {
        std::size_t idx = 0;
        const int v = std::stoi(text, &idx);
        if (idx != text.size()) {
            return false;
        }
        outVal = v;
        return true;
    } catch (...) {
        return false;
    }
}

} // namespace

void QuestionManager::Seed(std::uint32_t seed) noexcept {
    rng_ = (seed != 0u) ? seed : 0xA5A55A5Au;
    fallbackQuiz_.Seed(seed ^ 0x9E3779B9u);
}

std::uint32_t QuestionManager::NextRandom() noexcept {
    std::uint32_t x = rng_;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng_ = x;
    return x;
}

void QuestionManager::ShuffleChoices(MathQuestion& q) noexcept {
    // Fisher-Yates shuffle on the 3 choices while preserving correctIndex.
    for (int i = 2; i > 0; --i) {
        const int j = static_cast<int>(NextRandom() % static_cast<std::uint32_t>(i + 1));
        if (i != j) {
            std::swap(q.choices[static_cast<std::size_t>(i)], q.choices[static_cast<std::size_t>(j)]);
            if (q.correctIndex == i) {
                q.correctIndex = j;
            } else if (q.correctIndex == j) {
                q.correctIndex = i;
            }
        }
    }
}

bool QuestionManager::LoadFromFile(const std::string& filePath) {
    for (auto& pool : stagePools_) {
        pool.clear();
    }
    loadedCount_ = 0;
    invalidLineCount_ = 0;

    std::ifstream in(filePath);
    if (!in.is_open()) {
        return false;
    }

    std::string line;
    while (std::getline(in, line)) {
        const std::string trimmed = Trim(line);
        if (trimmed.empty() || trimmed[0] == '#') {
            continue;
        }

        std::vector<std::string> fields;
        std::stringstream ss(trimmed);
        std::string part;
        while (std::getline(ss, part, '|')) {
            fields.push_back(Trim(part));
        }

        if (fields.size() != 6) {
            ++invalidLineCount_;
            continue;
        }

        int stage = 0;
        int correctIdx = -1;
        if (!ParseIntStrict(fields[0], stage) || stage < 1 || stage > MathQuiz::kTotalStages) {
            ++invalidLineCount_;
            continue;
        }
        if (!ParseIntStrict(fields[5], correctIdx) || correctIdx < 0 || correctIdx > 2) {
            ++invalidLineCount_;
            continue;
        }

        const std::string& prompt = fields[1];
        const std::string& c0 = fields[2];
        const std::string& c1 = fields[3];
        const std::string& c2 = fields[4];
        if (prompt.empty() || c0.empty() || c1.empty() || c2.empty()) {
            ++invalidLineCount_;
            continue;
        }
        if (c0 == c1 || c0 == c2 || c1 == c2) {
            ++invalidLineCount_;
            continue;
        }

        MathQuestion q{};
        q.stage = stage;
        q.prompt = prompt;
        q.choices = {c0, c1, c2};
        q.correctIndex = correctIdx;
        q.correctAnswer = q.choices[static_cast<std::size_t>(correctIdx)];

        stagePools_[static_cast<std::size_t>(stage - 1)].push_back(std::move(q));
        ++loadedCount_;
    }

    return loadedCount_ > 0;
}

bool QuestionManager::HasLoadedQuestionsForStage(int stage) const noexcept {
    if (stage < 1 || stage > MathQuiz::kTotalStages) {
        return false;
    }
    return !stagePools_[static_cast<std::size_t>(stage - 1)].empty();
}

MathQuestion QuestionManager::GetQuestionForStage(int stage) {
    const int clamped = std::clamp(stage, 1, MathQuiz::kTotalStages);
    const auto& pool = stagePools_[static_cast<std::size_t>(clamped - 1)];
    if (!pool.empty()) {
        const std::size_t pick = static_cast<std::size_t>(NextRandom()) % pool.size();
        MathQuestion q = pool[pick];
        ShuffleChoices(q);
        return q;
    }
    return fallbackQuiz_.GenerateForStage(clamped);
}

} // namespace eyes
