#include "core/MathQuiz.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <vector>

namespace eyes {

namespace {

std::string FormatFraction(int num, int den) {
    if (den < 0) {
        num = -num;
        den = -den;
    }
    const int g = std::gcd(std::abs(num), den);
    num /= g;
    den /= g;
    if (den == 1) {
        return std::to_string(num);
    }
    return std::to_string(num) + "/" + std::to_string(den);
}

void AssignIntegerChoices(MathQuestion& q, int correctVal, bool allowNegative,
                          std::uint32_t rand1, std::uint32_t rand2, std::uint32_t randPos) {
    q.correctAnswer = std::to_string(correctVal);
    constexpr int kOffsets[] = {-10, -6, -4, -3, -2, -1, 1, 2, 3, 4, 6, 10};
    constexpr int kOffsetCount = static_cast<int>(sizeof(kOffsets) / sizeof(kOffsets[0]));

    int wrong1 = correctVal + 1;
    int wrong2 = correctVal + 2;

    for (int attempt = 0; attempt < 24; ++attempt) {
        const int cand = correctVal + kOffsets[(rand1 + static_cast<std::uint32_t>(attempt)) % kOffsetCount];
        if (cand != correctVal && (allowNegative || cand >= 0)) {
            wrong1 = cand;
            break;
        }
    }
    for (int attempt = 0; attempt < 24; ++attempt) {
        const int cand = correctVal + kOffsets[(rand2 + static_cast<std::uint32_t>(attempt)) % kOffsetCount];
        if (cand != correctVal && cand != wrong1 && (allowNegative || cand >= 0)) {
            wrong2 = cand;
            break;
        }
    }
    if (wrong2 == correctVal || wrong2 == wrong1) {
        wrong2 = wrong1 + 3;
        if (wrong2 == correctVal) {
            wrong2 += 1;
        }
    }

    q.correctIndex = static_cast<int>(randPos % 3);
    int wrongCursor = 0;
    const std::string wrongs[2] = {std::to_string(wrong1), std::to_string(wrong2)};
    for (int i = 0; i < 3; ++i) {
        if (i == q.correctIndex) {
            q.choices[static_cast<std::size_t>(i)] = q.correctAnswer;
        } else {
            q.choices[static_cast<std::size_t>(i)] = wrongs[wrongCursor++];
        }
    }
}

} // namespace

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

    // Stage 8 produces fraction strings; all other stages produce integer answers.
    if (clampedStage == 8) {
        struct FractionCase {
            const char* prompt;
            int num;
            int den;
            int altNum1;
            int altDen1;
            int altNum2;
            int altDen2;
        };
        constexpr FractionCase kCases[] = {
            {"1/2 + 1/4 = ?", 3, 4, 2, 6, 1, 4},
            {"3/4 - 1/2 = ?", 1, 4, 2, 2, 1, 2},
            {"2/3 + 1/6 = ?", 5, 6, 3, 9, 1, 2},
            {"5/6 - 1/3 = ?", 1, 2, 4, 3, 2, 6},
            {"1/3 + 1/6 = ?", 1, 2, 2, 9, 2, 3},
            {"3/5 + 1/5 = ?", 4, 5, 3, 10, 2, 5}
        };
        constexpr int kCount = static_cast<int>(sizeof(kCases) / sizeof(kCases[0]));
        const auto& c = kCases[NextRandom() % kCount];
        q.prompt = c.prompt;
        q.correctAnswer = FormatFraction(c.num, c.den);
        const std::string w1 = std::to_string(c.altNum1) + "/" + std::to_string(c.altDen1);
        const std::string w2 = std::to_string(c.altNum2) + "/" + std::to_string(c.altDen2);

        q.correctIndex = static_cast<int>(NextRandom() % 3);
        const std::string wrongs[2] = {
            (w1 != q.correctAnswer) ? w1 : "1/8",
            (w2 != q.correctAnswer && w2 != w1) ? w2 : "7/8"
        };
        int wc = 0;
        for (int i = 0; i < 3; ++i) {
            q.choices[static_cast<std::size_t>(i)] =
                (i == q.correctIndex) ? q.correctAnswer : wrongs[wc++];
        }
        return q;
    }

    int correctVal = 0;
    bool allowNegative = false;

    switch (clampedStage) {
        case 1: {
            // Stage 1: Basic addition
            const int a = RandomRange(3, 19);
            const int b = RandomRange(2, 16);
            correctVal = a + b;
            q.prompt = std::to_string(a) + " + " + std::to_string(b) + " = ?";
            break;
        }
        case 2: {
            // Stage 2: Basic subtraction
            const int b = RandomRange(3, 18);
            const int ans = RandomRange(2, 20);
            const int a = b + ans;
            correctVal = ans;
            q.prompt = std::to_string(a) + " - " + std::to_string(b) + " = ?";
            break;
        }
        case 3: {
            // Stage 3: Multiplication
            const int a = RandomRange(3, 12);
            const int b = RandomRange(4, 12);
            correctVal = a * b;
            q.prompt = std::to_string(a) + " x " + std::to_string(b) + " = ?";
            break;
        }
        case 4: {
            // Stage 4: Division
            const int divisor = RandomRange(3, 12);
            const int quotient = RandomRange(3, 14);
            const int dividend = divisor * quotient;
            correctVal = quotient;
            q.prompt = std::to_string(dividend) + " / " + std::to_string(divisor) + " = ?";
            break;
        }
        case 5: {
            // Stage 5: Mixed arithmetic
            const int a = RandomRange(12, 30);
            const int b = RandomRange(8, 22);
            const int c = RandomRange(4, 15);
            correctVal = a + b - c;
            q.prompt = std::to_string(a) + " + " + std::to_string(b) + " - " + std::to_string(c) + " = ?";
            break;
        }
        case 6: {
            // Stage 6: Order of operations
            const int a = RandomRange(4, 15);
            const int b = RandomRange(3, 9);
            const int c = RandomRange(2, 8);
            correctVal = a + b * c;
            q.prompt = std::to_string(a) + " + " + std::to_string(b) + " x " + std::to_string(c) + " = ?";
            break;
        }
        case 7: {
            // Stage 7: Negative numbers
            allowNegative = true;
            const int a = RandomRange(3, 12);
            const int b = a + RandomRange(4, 15);
            correctVal = a - b;
            q.prompt = std::to_string(a) + " - " + std::to_string(b) + " = ?";
            break;
        }
        case 9: {
            // Stage 9: Simple algebra
            const int a = RandomRange(2, 6);
            const int x = RandomRange(2, 11);
            const int b = RandomRange(3, 15);
            const int c = a * x + b;
            correctVal = x;
            q.prompt = std::to_string(a) + "x + " + std::to_string(b) + " = " + std::to_string(c) + ", x = ?";
            break;
        }
        default: {
            // Stage 10: Final advanced equation
            const int a = RandomRange(2, 5);
            const int b = RandomRange(1, 5);
            const int x = RandomRange(b + 2, b + 9);
            const int c = RandomRange(3, 12);
            const int d = a * (x - b) + c;
            correctVal = x;
            q.prompt = std::to_string(a) + "(x - " + std::to_string(b) + ") + " +
                       std::to_string(c) + " = " + std::to_string(d) + ", x = ?";
            break;
        }
    }

    AssignIntegerChoices(q, correctVal, allowNegative, NextRandom(), NextRandom(), NextRandom());
    return q;
}

} // namespace eyes
