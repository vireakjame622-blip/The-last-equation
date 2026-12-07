#include "core/SaveData.hpp"

#include <algorithm>
#include <fstream>
#include <sstream>

namespace tle {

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

void SaveManager::LoadHistory(const std::string& filePath, ds::DoublyLinkedList& outHistory) {
    outHistory.Clear();
    std::ifstream in(filePath);
    if (!in.is_open()) {
        return;
    }
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        std::stringstream ss(line);
        std::string fId, fName, fStages, fTime, fEsc, fScore;
        if (!std::getline(ss, fId, '|') ||
            !std::getline(ss, fName, '|') ||
            !std::getline(ss, fStages, '|') ||
            !std::getline(ss, fTime, '|') ||
            !std::getline(ss, fEsc, '|') ||
            !std::getline(ss, fScore, '|')) {
            continue;
        }
        try {
            ds::SessionRecord rec{};
            rec.sessionId = std::stoi(fId);
            rec.playerName = fName.empty() ? "Player" : fName;
            rec.stagesCompleted = std::clamp(std::stoi(fStages), 0, 10);
            rec.elapsedTimeSeconds = std::max(0.0f, std::stof(fTime));
            rec.escaped = (std::stoi(fEsc) != 0);
            rec.score = std::max(0, std::stoi(fScore));
            outHistory.InsertAtEnd(rec);
        } catch (...) {
        }
    }
    outHistory.ResetCursorToLast();
}

bool SaveManager::SaveHistory(const std::string& filePath, const ds::DoublyLinkedList& history) {
    std::ofstream out(filePath);
    if (!out.is_open()) {
        return false;
    }
    const auto records = history.TraverseForward();
    for (const auto& rec : records) {
        out << rec.sessionId << "|" << rec.playerName << "|" << rec.stagesCompleted << "|"
            << rec.elapsedTimeSeconds << "|" << (rec.escaped ? 1 : 0) << "|" << rec.score << "\n";
    }
    return out.good();
}

std::vector<ds::LeaderboardEntry> SaveManager::LoadLeaderboard(const std::string& filePath,
                                                               ds::BinarySearchTree* outBst) {
    std::vector<ds::LeaderboardEntry> entries;
    if (outBst != nullptr) {
        outBst->Clear();
    }
    std::ifstream in(filePath);
    if (!in.is_open()) {
        return entries;
    }
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        std::stringstream ss(line);
        std::string fName, fStages, fTime, fScore;
        if (!std::getline(ss, fName, '|') ||
            !std::getline(ss, fStages, '|') ||
            !std::getline(ss, fTime, '|') ||
            !std::getline(ss, fScore, '|')) {
            continue;
        }
        try {
            ds::LeaderboardEntry entry{};
            entry.playerName = fName.empty() ? "Player" : fName;
            entry.stagesCompleted = std::clamp(std::stoi(fStages), 0, 10);
            entry.elapsedTimeSeconds = std::max(0.0f, std::stof(fTime));
            entry.score = std::max(0, std::stoi(fScore));
            entries.push_back(entry);
            if (outBst != nullptr) {
                outBst->Insert(entry);
            }
        } catch (...) {
        }
    }
    return entries;
}

bool SaveManager::SaveLeaderboard(const std::string& filePath,
                                  const std::vector<ds::LeaderboardEntry>& entries) {
    std::ofstream out(filePath);
    if (!out.is_open()) {
        return false;
    }
    for (const auto& e : entries) {
        out << e.playerName << "|" << e.stagesCompleted << "|"
            << e.elapsedTimeSeconds << "|" << e.score << "\n";
    }
    return out.good();
}

} // namespace tle
