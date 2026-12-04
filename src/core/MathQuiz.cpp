#include "core/MathQuiz.hpp"

#include <algorithm>
#include <cmath>

namespace eyes {

void MathQuiz::Seed(std::uint32_t seed) noexcept {
    rng_ = (seed != 0u) ? seed : 0x9E3779B9u;
}

std::uint32_t MathQuiz::NextRandom() noexcept {
    std::uint32_t x = rng_;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng_ = x;
    return x;
}

int MathQuiz::RandomRange(int minVal, int maxVal) noexcept {
    if (minVal >= maxVal) {
        return minVal;
    }
    const std::uint32_t span = static_cast<std::uint32_t>(maxVal - minVal + 1);
    return minVal + static_cast<int>(NextRandom() % span);
}

MathQuestion MathQuiz::GenerateForStage(int stage) noexcept {
    const int clampedStage = std::clamp(stage, 1, kTotalStages);
    MathQuestion q{};
    q.stage = clampedStage;

    // Gradually increase difficulty across the 10 stages.
    if (clampedStage <= 2) {
        // Stages 1-2: single/small double-digit addition & subtraction.
        const int a = RandomRange(4, 15 + clampedStage * 5);
        const int b = RandomRange(2, 12 + clampedStage * 3);
        if (NextRandom() % 2 == 0) {
            q.correctAnswer = a + b;
            q.prompt = std::to_string(a) + " + " + std::to_string(b) + " = ?";
        } else {
            const int hi = std::max(a, b) + 4;
            const int lo = std::min(a, b);
            q.correctAnswer = hi - lo;
            q.prompt = std::to_string(hi) + " - " + std::to_string(lo) + " = ?";
        }
    } else if (clampedStage <= 4) {
        // Stages 3-4: 2-digit addition/subtraction & basic multiplication.
        const int mode = static_cast<int>(NextRandom() % 3);
        if (mode == 0) {
            const int a = RandomRange(18, 45);
            const int b = RandomRange(12, 39);
            q.correctAnswer = a + b;
            q.prompt = std::to_string(a) + " + " + std::to_string(b) + " = ?";
        } else if (mode == 1) {
            const int a = RandomRange(35, 78);
            const int b = RandomRange(14, 34);
            q.correctAnswer = a - b;
            q.prompt = std::to_string(a) + " - " + std::to_string(b) + " = ?";
        } else {
            const int a = RandomRange(3, 9);
            const int b = RandomRange(4, 9);
            q.correctAnswer = a * b;
            q.prompt = std::to_string(a) + " x " + std::to_string(b) + " = ?";
        }
    } else if (clampedStage <= 6) {
        // Stages 5-6: larger multiplication & exact integer division.
        if (NextRandom() % 2 == 0) {
            const int a = RandomRange(6, 13);
            const int b = RandomRange(6, 12);
            q.correctAnswer = a * b;
            q.prompt = std::to_string(a) + " x " + std::to_string(b) + " = ?";
        } else {
            const int divisor = RandomRange(3, 12);
            const int quotient = RandomRange(4, 14);
            const int dividend = divisor * quotient;
            q.correctAnswer = quotient;
            q.prompt = std::to_string(dividend) + " / " + std::to_string(divisor) + " = ?";
        }
    } else if (clampedStage <= 8) {
        // Stages 7-8: two-step order-of-operations expressions.
        if (NextRandom() % 2 == 0) {
            const int a = RandomRange(4, 11);
            const int b = RandomRange(3, 9);
            const int c = RandomRange(5, 22);
            q.correctAnswer = a * b + c;
            q.prompt = std::to_string(a) + " x " + std::to_string(b) + " + " + std::to_string(c) + " = ?";
        } else {
            const int divisor = RandomRange(3, 9);
            const int quotient = RandomRange(4, 12);
            const int c = RandomRange(6, 19);
            q.correctAnswer = quotient + c;
            q.prompt = std::to_string(divisor * quotient) + " / " + std::to_string(divisor) + " + " + std::to_string(c) + " = ?";
        }
    } else {
        // Stages 9-10: multi-step expressions with parentheses or subtraction.
        if (NextRandom() % 2 == 0) {
            const int a = RandomRange(7, 14);
            const int b = RandomRange(5, 11);
            const int c = RandomRange(8, 25);
            q.correctAnswer = a * b - c;
            q.prompt = std::to_string(a) + " x " + std::to_string(b) + " - " + std::to_string(c) + " = ?";
        } else {
            const int a = RandomRange(5, 15);
            const int b = RandomRange(4, 12);
            const int c = RandomRange(3, 7);
            q.correctAnswer = (a + b) * c;
            q.prompt = "(" + std::to_string(a) + " + " + std::to_string(b) + ") x " + std::to_string(c) + " = ?";
        }
    }

    // Generate two distinct plausible wrong answers.
    constexpr int kOffsets[] = {-10, -5, -4, -3, -2, -1, 1, 2, 3, 4, 5, 10};
    constexpr int kOffsetCount = static_cast<int>(sizeof(kOffsets) / sizeof(kOffsets[0]));

    int wrong1 = q.correctAnswer + 1;
    int wrong2 = q.correctAnswer + 2;

    for (int attempt = 0; attempt < 24; ++attempt) {
        const int cand = q.correctAnswer + kOffsets[NextRandom() % kOffsetCount];
        if (cand != q.correctAnswer && cand >= 0) {
            wrong1 = cand;
            break;
        }
    }
    for (int attempt = 0; attempt < 24; ++attempt) {
        const int cand = q.correctAnswer + kOffsets[NextRandom() % kOffsetCount];
        if (cand != q.correctAnswer && cand != wrong1 && cand >= 0) {
            wrong2 = cand;
            break;
        }
    }
    if (wrong2 == q.correctAnswer || wrong2 == wrong1) {
        wrong2 = wrong1 + 3;
        if (wrong2 == q.correctAnswer) {
            wrong2 += 1;
        }
    }

    // Randomize which of the 3 doors holds the correct answer.
    q.correctIndex = static_cast<int>(NextRandom() % 3);
    int wrongCursor = 0;
    const int wrongs[2] = {wrong1, wrong2};
    for (int i = 0; i < 3; ++i) {
        if (i == q.correctIndex) {
            q.choices[static_cast<std::size_t>(i)] = q.correctAnswer;
        } else {
            q.choices[static_cast<std::size_t>(i)] = wrongs[wrongCursor++];
        }
    }

    return q;
}

} // namespace eyes
