#pragma once

#include "audio/AudioManager.hpp"
#include "core/LevelManager.hpp"
#include "core/SaveData.hpp"
#include "ds/BinarySearchTree.hpp"
#include "ds/CircularLinkedList.hpp"
#include "ds/DoublyLinkedList.hpp"
#include "ds/SortingAlgorithms.hpp"
#include "render/AssetManager.hpp"
#include "render/HudRenderer.hpp"
#include "render/Renderer3D.hpp"
#include "raylib.h"

#include <string>
#include <vector>

namespace tle {

enum class ScreenState {
    Menu = 0,
    Practice,
    Leaderboard,
    GameHistory,
    Controls,
    Settings,
    Playing,
    Paused,
    Victory,
    GameOver
};

/// Top-level Game class owning window lifecycle, screens, data structure views, and main loop.
class Game {
public:
    int Run(bool smokeTest = false);

private:
    ScreenState screen_ = ScreenState::Menu;
    bool shouldQuit_ = false;
    float mouseSensitivity_ = 0.0024f;
    std::string questionsPath_;
    std::string savePath_ = "savegame.txt";
    std::string historyPath_ = "history.txt";
    std::string leaderboardPath_ = "leaderboard.txt";
    SaveRecord saveRecord_{};

    // Data structures integrated into menus & persistence
    ds::DoublyLinkedList sessionHistory_;
    ds::CircularLinkedList practiceCircle_;
    std::vector<ds::LeaderboardEntry> leaderboardEntries_;
    ds::BinarySearchTree leaderboardBst_;

    // Practice Mode state
    int practiceAnswered_ = 0;
    int practiceCorrect_ = 0;
    std::string practiceFeedback_;
    bool practiceFeedbackCorrect_ = false;

    // Leaderboard UI state
    ds::SortAlgorithmKind sortAlgo_ = ds::SortAlgorithmKind::Bubble;
    ds::SortCriteria sortCriteria_ = ds::SortCriteria::StagesAndTime;
    int bstTraversalMode_ = 0; // 0 = Sorted List, 1 = Inorder, 2 = Preorder, 3 = Postorder

    LevelManager level_;
    AssetManager assets_;
    Renderer3D renderer_;
    HudRenderer hud_;
    AudioManager audio_;

    bool Initialize();
    void Shutdown();
    void StartNewRun();
    void InitPracticeMode();
    void SaveProgress(bool escaped);

    void UpdateMenu();
    void UpdateSimpleBackScreen();
    void UpdatePlaying(float dt);
    void UpdatePaused();
    void UpdateEndScreen();

    void DrawMenu();
    void DrawPractice();
    void DrawLeaderboard();
    void DrawGameHistory();
    void DrawControls();
    void DrawSettings();
    void DrawPaused();
    void DrawEndScreen(bool victory);
    bool DrawButton(Rectangle bounds, const char* label, int fontSize = 20) const;
};

} // namespace tle
