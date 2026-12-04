#pragma once

#include <string>

namespace eyes {

/// Persistent player progress stored in savegame.txt.
struct SaveRecord {
    int highestStageReached = 0;
    int bestCompletedChallenges = 0;
    int totalEscapes = 0;
    float bestTimeSeconds = 0.0f;
};

/// Reads and writes savegame.txt cleanly without external dependencies.
class SaveManager {
public:
    static SaveRecord Load(const std::string& filePath);
    static bool Save(const std::string& filePath, const SaveRecord& record);
    static void RecordRun(SaveRecord& record, int currentStage, int stagesCompleted,
                          bool escaped, float elapsedTimeSeconds) noexcept;
};

} // namespace eyes
