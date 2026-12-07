#pragma once

#include <string>
#include <utility>
#include <vector>

namespace tle::ds {

struct LeaderboardEntry {
    std::string playerName = "Player";
    int stagesCompleted = 0;
    float elapsedTimeSeconds = 0.0f;
    int score = 0;
};

enum class SortCriteria {
    StagesAndTime = 0, // Highest stagesCompleted first, fastest elapsedTimeSeconds second
    CompletionTime,    // Fastest elapsedTimeSeconds first, highest stagesCompleted second
    Score              // Highest score first, fastest elapsedTimeSeconds second
};

enum class SortAlgorithmKind {
    Bubble = 0,
    Selection,
    Insertion
};

/// Returns true if `a` should come BEFORE `b` under the given criteria.
inline bool ComesBefore(const LeaderboardEntry& a, const LeaderboardEntry& b, SortCriteria criteria) noexcept {
    switch (criteria) {
        case SortCriteria::StagesAndTime:
            if (a.stagesCompleted != b.stagesCompleted) {
                return a.stagesCompleted > b.stagesCompleted;
            }
            if (a.elapsedTimeSeconds != b.elapsedTimeSeconds) {
                return a.elapsedTimeSeconds < b.elapsedTimeSeconds;
            }
            return a.score > b.score;
        case SortCriteria::CompletionTime:
            if (a.elapsedTimeSeconds != b.elapsedTimeSeconds) {
                return a.elapsedTimeSeconds < b.elapsedTimeSeconds;
            }
            return a.stagesCompleted > b.stagesCompleted;
        case SortCriteria::Score:
            if (a.score != b.score) {
                return a.score > b.score;
            }
            return a.elapsedTimeSeconds < b.elapsedTimeSeconds;
    }
    return false;
}

/// Manual Bubble Sort — O(n^2) time, O(1) extra space.
inline void BubbleSort(std::vector<LeaderboardEntry>& entries, SortCriteria criteria) {
    const std::size_t n = entries.size();
    if (n < 2) return;
    for (std::size_t i = 0; i < n - 1; ++i) {
        bool swapped = false;
        for (std::size_t j = 0; j < n - 1 - i; ++j) {
            if (ComesBefore(entries[j + 1], entries[j], criteria)) {
                std::swap(entries[j], entries[j + 1]);
                swapped = true;
            }
        }
        if (!swapped) break;
    }
}

/// Manual Selection Sort — O(n^2) time, O(1) extra space.
inline void SelectionSort(std::vector<LeaderboardEntry>& entries, SortCriteria criteria) {
    const std::size_t n = entries.size();
    if (n < 2) return;
    for (std::size_t i = 0; i < n - 1; ++i) {
        std::size_t bestIdx = i;
        for (std::size_t j = i + 1; j < n; ++j) {
            if (ComesBefore(entries[j], entries[bestIdx], criteria)) {
                bestIdx = j;
            }
        }
        if (bestIdx != i) {
            std::swap(entries[i], entries[bestIdx]);
        }
    }
}

/// Manual Insertion Sort — O(n^2) worst-case, O(n) best-case, O(1) extra space.
inline void InsertionSort(std::vector<LeaderboardEntry>& entries, SortCriteria criteria) {
    const std::size_t n = entries.size();
    for (std::size_t i = 1; i < n; ++i) {
        LeaderboardEntry key = entries[i];
        std::size_t j = i;
        while (j > 0 && ComesBefore(key, entries[j - 1], criteria)) {
            entries[j] = entries[j - 1];
            --j;
        }
        entries[j] = key;
    }
}

inline void SortLeaderboard(std::vector<LeaderboardEntry>& entries,
                            SortAlgorithmKind algo,
                            SortCriteria criteria) {
    switch (algo) {
        case SortAlgorithmKind::Bubble: BubbleSort(entries, criteria); break;
        case SortAlgorithmKind::Selection: SelectionSort(entries, criteria); break;
        case SortAlgorithmKind::Insertion: InsertionSort(entries, criteria); break;
    }
}

} // namespace tle::ds
