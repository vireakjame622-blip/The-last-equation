#pragma once

#include "audio/AudioSystem.hpp"
#include "core/GameSimulation.hpp"
#include "core/SaveData.hpp"
#include "render/AssetManager.hpp"
#include "render/HudRenderer.hpp"
#include "render/Renderer3D.hpp"
#include "raylib.h"

#include <string>

namespace eyes {

enum class ScreenState {
    Menu = 0,
    Controls,
    Playing,
    Paused,
    Jumpscare,
    Victory,
    GameOver
};

/// Top-level application owner managing window lifecycle, screen state machine, and game loop.
class GameApp {
public:
    int Run(bool smokeTest = false, const std::string& screenshotDir = "");

private:
    ScreenState screen_ = ScreenState::Menu;
    bool shouldQuit_ = false;
    bool showMinimap_ = false;
    float jumpscareTimer_ = 0.0f;
    std::string mapPath_;
    std::string questionsPath_;
    std::string savePath_ = "savegame.txt";
    SaveRecord saveRecord_{};

    GameSimulation sim_;
    AssetManager assets_;
    Renderer3D renderer_;
    HudRenderer hud_;
    AudioSystem audio_;

    bool Initialize();
    void Shutdown();
    void StartNewRun();
    void SaveProgress(bool escaped);

    void UpdateMenu();
    void UpdateControls();
    void UpdatePlaying(float dt);
    void UpdatePaused();
    void UpdateJumpscare(float dt);
    void UpdateEndScreen();

    void DrawMenu();
    void DrawControls();
    void DrawPaused();
    void DrawEndScreen(bool victory);
    bool DrawButton(Rectangle bounds, const char* label) const;
};

} // namespace eyes
