#include "core/SaveData.hpp"

#include <algorithm>
#include <fstream>
#include <sstream>

namespace eyes {

SaveRecord SaveManager::Load(const std::string& filePath) {
    SaveRecord rec{};
    std::ifstream in(filePath);
    if (!in.is_open()) {
        return rec;
    }

    std::string line;
    while (std::getline(in, line)) {
        const std::size_t eq = line.find('=');
        if (eq == std::string::npos) {
            continue;
        }
        const std::string key = line.substr(0, eq);
        const std::string val = line.substr(eq + 1);
        try {
            if (key == "highest_stage") {
                rec.highestStageReached = std::clamp(std::stoi(val), 0, 10);
            } else if (key == "best_completed") {
                rec.bestCompletedChallenges = std::clamp(std::stoi(val), 0, 10);
            } else if (key == "total_escapes") {
                rec.totalEscapes = std::max(0, std::stoi(val));
            } else if (key == "best_time_seconds") {
                rec.bestTimeSeconds = std::max(0.0f, std::stof(val));
            }
        } catch (...) {
            // Ignore malformed individual entries and keep safe defaults.
        }
    }
    return rec;
}

bool SaveManager::Save(const std::string& filePath, const SaveRecord& record) {
    std::ofstream out(filePath);
    if (!out.is_open()) {
        return false;
    }
    out << "highest_stage=" << std::clamp(record.highestStageReached, 0, 10) << "\n";
    out << "best_completed=" << std::clamp(record.bestCompletedChallenges, 0, 10) << "\n";
    out << "total_escapes=" << std::max(0, record.totalEscapes) << "\n";
    out << "best_time_seconds=" << std::max(0.0f, record.bestTimeSeconds) << "\n";
    return out.good();
}

void SaveManager::RecordRun(SaveRecord& record, int currentStage, int stagesCompleted,
                            bool escaped, float elapsedTimeSeconds) noexcept {
    record.highestStageReached = std::max(record.highestStageReached, std::clamp(currentStage, 0, 10));
    record.bestCompletedChallenges = std::max(record.bestCompletedChallenges, std::clamp(stagesCompleted, 0, 10));
    if (escaped) {
        ++record.totalEscapes;
        if (record.bestTimeSeconds <= 0.0f || elapsedTimeSeconds < record.bestTimeSeconds) {
            record.bestTimeSeconds = elapsedTimeSeconds;
        }
    }
}

} // namespace eyes
