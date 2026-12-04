#include "app/GameApp.hpp"

#include <algorithm>
#include <string>

namespace eyes {

namespace {

std::string ResolveAssetPath(const std::string& relative) {
    if (FileExists(relative.c_str())) {
        return relative;
    }
    const std::string appDir = GetApplicationDirectory();
    const std::string nearExe = appDir + relative;
    if (FileExists(nearExe.c_str())) {
        return nearExe;
    }
    return relative;
}

} // namespace

int GameApp::Run(bool smokeTest, const std::string& screenshotDir) {
    if (!Initialize()) {
        Shutdown();
        return 1;
    }

    if (!screenshotDir.empty()) {
        MakeDirectory(screenshotDir.c_str());

        const auto saveFrame = [&](const char* fileName, auto&& drawFn) {
            BeginDrawing();
            drawFn();
            EndDrawing();
            Image shot = LoadImageFromScreen();
            const std::string outPath = screenshotDir + "/" + fileName;
            ExportImage(shot, outPath.c_str());
            UnloadImage(shot);
        };

        // 1. Main menu screenshot
        saveFrame("01_menu.png", [&]() { DrawMenu(); });

        // 2. Starting foyer with flashlight + doorway & pillar view
        sim_.StartFromFile(mapPath_);
        const Camera3D cam2 = renderer_.BuildPlayerCamera(sim_, 1.0f, false);
        saveFrame("02_foyer.png", [&]() {
            renderer_.RenderWorld(sim_, assets_, 1.0f, false);
            hud_.DrawPlayingHud(sim_, cam2, false, 1.0f);
        });

        // 3. Strafe to west foyer archway (col 10), walk north into South Shrine facing Money Bag + Minimap
        PlayerInput strafeLeft{};
        strafeLeft.moveRight = -1.0f;
        for (int i = 0; i < 32; ++i) {
            sim_.Step(strafeLeft, false, false, 0.05f);
        }
        PlayerInput moveNorth{};
        moveNorth.moveForward = 1.0f;
        for (int i = 0; i < 52; ++i) {
            sim_.Step(moveNorth, false, false, 0.05f);
        }
        PlayerInput turnSlightlyRight{};
        turnSlightlyRight.lookDeltaX = 0.52f;
        sim_.Step(turnSlightlyRight, false, false, 0.016f);
        const Camera3D cam3 = renderer_.BuildPlayerCamera(sim_, 2.5f, false);
        saveFrame("03_shrine_loot_minimap.png", [&]() {
            renderer_.RenderWorld(sim_, assets_, 2.5f, false);
            hud_.DrawPlayingHud(sim_, cam3, true, 2.5f);
        });

        // 4. Advance to the center shrine Eye Rune, collect it, and activate Eye Vision ("Through Her Eyes")
        sim_.StartFromFile(mapPath_);
        for (int i = 0; i < 32; ++i) {
            sim_.Step(strafeLeft, false, false, 0.05f);
        }
        for (int i = 0; i < 95; ++i) {
            sim_.Step(moveNorth, false, false, 0.05f);
        }
        PlayerInput lookRightToCenter{};
        lookRightToCenter.lookDeltaX = 1.35f;
        sim_.Step(lookRightToCenter, false, false, 0.016f);
        for (int i = 0; i < 24; ++i) {
            sim_.Step(moveNorth, false, false, 0.05f);
        }
        sim_.Step(PlayerInput{}, true, false, 0.016f);  // Pick up Eye Rune at (12, 13)
        sim_.Step(PlayerInput{}, false, true, 0.016f);  // Activate Eye Vision
        const Camera3D cam4 = renderer_.BuildPlayerCamera(sim_, 3.5f, false);
        saveFrame("04_eye_vision.png", [&]() {
            renderer_.RenderWorld(sim_, assets_, 3.5f, false);
            hud_.DrawPlayingHud(sim_, cam4, false, 3.5f);
        });

        // 5. Face Krasue at close range in a hallway so RUN! alert and threat vignette are active
        sim_.StartFromLines({
            "#######",
            "#P..M.#",
            "#######"
        });
        PlayerInput lookEast{};
        lookEast.lookDeltaX = 1.5708f;
        sim_.Step(lookEast, false, false, 0.016f);
        // Step forward briefly so sprint noise triggers Krasue to turn and chase toward player.
        PlayerInput sprintStep{};
        sprintStep.moveForward = 1.0f;
        sprintStep.sprint = true;
        for (int i = 0; i < 10; ++i) {
            sim_.Step(sprintStep, false, false, 0.05f);
        }
        for (int i = 0; i < 16; ++i) {
            sim_.Step(PlayerInput{}, false, false, 0.05f);
        }
        // Choose t=0.0 so sin(t*14) >= 0 and RUN! banner is visible in capture.
        const Camera3D cam5 = renderer_.BuildPlayerCamera(sim_, 0.0f, false);
        saveFrame("05_krasue_run.png", [&]() {
            renderer_.RenderWorld(sim_, assets_, 0.0f, false);
            hud_.DrawPlayingHud(sim_, cam5, false, 0.0f);
        });

        TraceLog(LOG_INFO, "SCREENSHOTS_OK");
        Shutdown();
        return 0;
    }

    if (smokeTest) {
        // Render one normal frame and one Eye-Vision frame to verify the GPU/shader pipeline.
        for (int frame = 0; frame < 2; ++frame) {
            const float timeSec = static_cast<float>(GetTime());
            const Camera3D cam = renderer_.BuildPlayerCamera(sim_, timeSec, false);
            BeginDrawing();
            renderer_.RenderWorld(sim_, assets_, timeSec, false);
            hud_.DrawPlayingHud(sim_, cam, true, timeSec);
            EndDrawing();
        }
        TraceLog(LOG_INFO, "SMOKE_TEST_OK");
        Shutdown();
        return 0;
    }

    while (!WindowShouldClose() && !shouldQuit_) {
        if (IsWindowResized()) {
            renderer_.ResizeRenderTarget(GetScreenWidth(), GetScreenHeight());
        }

        const float dt = std::min(GetFrameTime(), 0.05f);
        const float timeSec = static_cast<float>(GetTime());

        switch (screen_) {
            case ScreenState::Menu:
                UpdateMenu();
                break;
            case ScreenState::Playing:
                UpdatePlaying(dt);
                break;
            case ScreenState::Paused:
                UpdatePaused();
                break;
            case ScreenState::Jumpscare:
                UpdateJumpscare(dt);
                break;
            case ScreenState::Victory:
            case ScreenState::GameOver:
                UpdateEndScreen();
                break;
        }

        BeginDrawing();
        switch (screen_) {
            case ScreenState::Menu:
                DrawMenu();
                break;
            case ScreenState::Playing: {
                const Camera3D cam = renderer_.BuildPlayerCamera(sim_, timeSec, false);
                renderer_.RenderWorld(sim_, assets_, timeSec, false);
                hud_.DrawPlayingHud(sim_, cam, showMinimap_, timeSec);
                break;
            }
            case ScreenState::Paused:
                renderer_.RenderWorld(sim_, assets_, timeSec, false);
                DrawPaused();
                break;
            case ScreenState::Jumpscare:
                renderer_.RenderWorld(sim_, assets_, timeSec, true);
                hud_.DrawJumpscareOverlay(1.0f - (jumpscareTimer_ / 1.25f));
                break;
            case ScreenState::Victory:
                DrawEndScreen(true);
                break;
            case ScreenState::GameOver:
                DrawEndScreen(false);
                break;
        }
        EndDrawing();
    }

    Shutdown();
    return 0;
}

bool GameApp::Initialize() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(1280, 720, "EYES - The Horror Game (C++ / raylib)");
    SetExitKey(KEY_NULL); // Reserve ESC for in-game pause rather than exiting immediately.
    SetTargetFPS(60);

    mapPath_ = ResolveAssetPath("assets/maps/mansion_floor1.txt");
    const std::string vsPath = ResolveAssetPath("assets/shaders/horror.vs");
    const std::string fsPath = ResolveAssetPath("assets/shaders/horror.fs");

    if (!assets_.LoadAll(vsPath.c_str(), fsPath.c_str())) {
        TraceLog(LOG_ERROR, "Failed to load shaders/assets.");
        return false;
    }
    if (!renderer_.Initialize(assets_, GetScreenWidth(), GetScreenHeight())) {
        TraceLog(LOG_ERROR, "Failed to initialize 3D renderer.");
        return false;
    }
    audio_.Initialize();

    if (!sim_.StartFromFile(mapPath_)) {
        TraceLog(LOG_ERROR, "Failed to load map file: %s", mapPath_.c_str());
        return false;
    }
    return true;
}

void GameApp::Shutdown() {
    EnableCursor();
    audio_.Shutdown();
    renderer_.Shutdown();
    assets_.UnloadAll();
    if (IsWindowReady()) {
        CloseWindow();
    }
}

void GameApp::StartNewRun() {
    sim_.SetQuizSeed(static_cast<std::uint32_t>(GetTime() * 1000.0) + 1337u);
    sim_.StartFromFile(mapPath_);
    showMinimap_ = false;
    screen_ = ScreenState::Playing;
    DisableCursor();
}

void GameApp::UpdateMenu() {
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
        StartNewRun();
    }
    if (IsKeyPressed(KEY_ESCAPE)) {
        shouldQuit_ = true;
    }
}

void GameApp::UpdatePlaying(float dt) {
    if (IsKeyPressed(KEY_ESCAPE)) {
        screen_ = ScreenState::Paused;
        audio_.StopLoops();
        EnableCursor();
        return;
    }
    if (IsKeyPressed(KEY_M)) {
        showMinimap_ = !showMinimap_;
    }

    const Vector2 mouseDelta = GetMouseDelta();
    constexpr float kMouseSensitivity = 0.0024f;

    PlayerInput input{};
    if (IsKeyDown(KEY_W)) input.moveForward += 1.0f;
    if (IsKeyDown(KEY_S)) input.moveForward -= 1.0f;
    if (IsKeyDown(KEY_D)) input.moveRight += 1.0f;
    if (IsKeyDown(KEY_A)) input.moveRight -= 1.0f;
    input.lookDeltaX = mouseDelta.x * kMouseSensitivity;
    input.lookDeltaY = mouseDelta.y * kMouseSensitivity;
    input.sprint = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    input.toggleFlashlight = IsKeyPressed(KEY_F);

    const bool interactPressed = IsKeyPressed(KEY_E) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    const bool eyePressed = IsKeyPressed(KEY_Q) || IsMouseButtonPressed(MOUSE_BUTTON_RIGHT);

    const SimulationEvents events = sim_.Step(input, interactPressed, eyePressed, dt);
    audio_.UpdatePlaying(events, sim_.Monster().ThreatLevel(), dt);

    if (events.caught || sim_.Outcome() == GameOutcome::Caught) {
        jumpscareTimer_ = 1.25f;
        screen_ = ScreenState::Jumpscare;
        audio_.PlayJumpscare();
    } else if (events.escaped || sim_.Outcome() == GameOutcome::Escaped) {
        audio_.StopLoops();
        screen_ = ScreenState::Victory;
        EnableCursor();
    }
}

void GameApp::UpdatePaused() {
    if (IsKeyPressed(KEY_ESCAPE)) {
        screen_ = ScreenState::Playing;
        DisableCursor();
    }
}

void GameApp::UpdateJumpscare(float dt) {
    jumpscareTimer_ -= dt;
    if (jumpscareTimer_ <= 0.0f) {
        screen_ = ScreenState::GameOver;
        EnableCursor();
    }
}

void GameApp::UpdateEndScreen() {
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_R)) {
        StartNewRun();
    } else if (IsKeyPressed(KEY_ESCAPE)) {
        screen_ = ScreenState::Menu;
    }
}

bool GameApp::DrawButton(Rectangle bounds, const char* label) const {
    const Vector2 mouse = GetMousePosition();
    const bool hovered = CheckCollisionPointRec(mouse, bounds);
    const Color bg = hovered ? Color{95, 22, 34, 240} : Color{32, 22, 30, 220};
    const Color border = hovered ? Color{235, 70, 85, 255} : Color{125, 85, 95, 220};

    DrawRectangleRec(bounds, bg);
    DrawRectangleLinesEx(bounds, 2.0f, border);

    const int tw = MeasureText(label, 24);
    DrawText(label,
             static_cast<int>(bounds.x + bounds.width * 0.5f) - tw / 2,
             static_cast<int>(bounds.y + bounds.height * 0.5f) - 12,
             24, RAYWHITE);

    return hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

void GameApp::DrawMenu() {
    const int sw = GetScreenWidth();
    const int sh = GetScreenHeight();
    ClearBackground(Color{9, 7, 12, 255});

    const char* title = "EYES";
    const int tw = MeasureText(title, 84);
    DrawText(title, sw / 2 - tw / 2, sh / 7, 84, Color{215, 32, 46, 255});

    const char* sub = "THE HORROR GAME  -  ABANDONED MANSION";
    const int subW = MeasureText(sub, 20);
    DrawText(sub, sw / 2 - subW / 2, sh / 7 + 92, 20, Color{190, 175, 185, 255});

    const int boxW = 580;
    const int boxH = 215;
    const int boxX = sw / 2 - boxW / 2;
    const int boxY = sh / 2 - 70;
    DrawRectangle(boxX, boxY, boxW, boxH, Color{18, 15, 22, 230});
    DrawRectangleLines(boxX, boxY, boxW, boxH, Color{95, 60, 75, 220});

    DrawText("OBJECTIVE: Solve 10 Math Door Stages and escape via the Exit Door.", boxX + 24, boxY + 20, 17, GOLD);
    DrawText("WASD : Move     |   SHIFT : Sprint     |   MOUSE : Look", boxX + 24, boxY + 56, 17, LIGHTGRAY);
    DrawText("E / LMB : Choose Answer Door, Collect Bags/Eyes, Escape", boxX + 24, boxY + 86, 17, LIGHTGRAY);
    DrawText("Q / RMB : Use Eye Rune (See through Krasue's eyes!)", boxX + 24, boxY + 116, 17, Color{220, 155, 245, 255});
    DrawText("F : Toggle Flashlight    |    M : Minimap    |    ESC : Pause", boxX + 24, boxY + 146, 17, LIGHTGRAY);
    DrawText("Wrong answers alert Krasue! When RUN! flashes, sprint away!", boxX + 24, boxY + 178, 17, Color{235, 80, 90, 255});

    if (DrawButton(Rectangle{static_cast<float>(sw / 2 - 130), static_cast<float>(boxY + boxH + 28), 260, 50}, "ENTER MANSION")) {
        StartNewRun();
    }
    if (DrawButton(Rectangle{static_cast<float>(sw / 2 - 130), static_cast<float>(boxY + boxH + 92), 260, 46}, "QUIT")) {
        shouldQuit_ = true;
    }
}

void GameApp::DrawPaused() {
    const int sw = GetScreenWidth();
    const int sh = GetScreenHeight();
    DrawRectangle(0, 0, sw, sh, Color{4, 4, 8, 185});

    const char* title = "PAUSED";
    const int tw = MeasureText(title, 54);
    DrawText(title, sw / 2 - tw / 2, sh / 4, 54, RAYWHITE);

    if (DrawButton(Rectangle{static_cast<float>(sw / 2 - 130), static_cast<float>(sh / 2 - 30), 260, 50}, "RESUME")) {
        screen_ = ScreenState::Playing;
        DisableCursor();
    }
    if (DrawButton(Rectangle{static_cast<float>(sw / 2 - 130), static_cast<float>(sh / 2 + 34), 260, 50}, "RESTART")) {
        StartNewRun();
    }
    if (DrawButton(Rectangle{static_cast<float>(sw / 2 - 130), static_cast<float>(sh / 2 + 98), 260, 50}, "MAIN MENU")) {
        screen_ = ScreenState::Menu;
    }
}

void GameApp::DrawEndScreen(bool victory) {
    const int sw = GetScreenWidth();
    const int sh = GetScreenHeight();
    ClearBackground(victory ? Color{8, 18, 14, 255} : Color{22, 5, 8, 255});

    const char* title = victory ? "YOU ESCAPED!" : "CAUGHT BY KRASUE";
    const Color titleColor = victory ? Color{110, 245, 145, 255} : Color{230, 30, 40, 255};
    const int tw = MeasureText(title, 60);
    DrawText(title, sw / 2 - tw / 2, sh / 4, 60, titleColor);

    const char* stats1 = TextFormat("Math Stages: %d / %d   |   Money Bags: %d / %d",
                                    sim_.StagesCompleted(), sim_.TotalStages(),
                                    sim_.BagsCollected(), sim_.TotalBags());
    const char* stats2 = TextFormat("Time: %.1f s   |   Wrong Doors: %d   |   Eyes Used: %d",
                                    sim_.ElapsedTime(), sim_.WrongAttempts(), sim_.EyesUsed());
    DrawText(stats1, sw / 2 - MeasureText(stats1, 26) / 2, sh / 2 - 48, 26, RAYWHITE);
    DrawText(stats2, sw / 2 - MeasureText(stats2, 22) / 2, sh / 2 - 10, 22, LIGHTGRAY);

    if (DrawButton(Rectangle{static_cast<float>(sw / 2 - 130), static_cast<float>(sh / 2 + 52), 260, 50}, "PLAY AGAIN")) {
        StartNewRun();
    }
    if (DrawButton(Rectangle{static_cast<float>(sw / 2 - 130), static_cast<float>(sh / 2 + 116), 260, 48}, "MAIN MENU")) {
        screen_ = ScreenState::Menu;
    }
}

} // namespace eyes
