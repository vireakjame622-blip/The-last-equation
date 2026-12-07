#pragma once

#include "ds/BinarySearchTree.hpp"
#include "ds/DoublyLinkedList.hpp"
#include "ds/SortingAlgorithms.hpp"

#include <string>
#include <vector>

namespace tle {

/// Persistent player progress stored in savegame.txt.
struct SaveRecord {
    int highestStageReached = 0;
    int bestCompletedChallenges = 0;
    int totalEscapes = 0;
    float bestTimeSeconds = 0.0f;
};

/// Reads and writes savegame.txt, history.txt (DLL), and leaderboard.txt (BST / Sorting).
class SaveManager {
public:
    static SaveRecord Load(const std::string& filePath);
    static bool Save(const std::string& filePath, const SaveRecord& record);
    static void RecordRun(SaveRecord& record, int currentStage, int stagesCompleted,
                          bool escaped, float elapsedTimeSeconds) noexcept;

    static void LoadHistory(const std::string& filePath, ds::DoublyLinkedList& outHistory);
    static bool SaveHistory(const std::string& filePath, const ds::DoublyLinkedList& history);

    static std::vector<ds::LeaderboardEntry> LoadLeaderboard(const std::string& filePath,
                                                             ds::BinarySearchTree* outBst = nullptr);
    static bool SaveLeaderboard(const std::string& filePath,
                                const std::vector<ds::LeaderboardEntry>& entries);
};

} // namespace tle
