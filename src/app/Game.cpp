#include "app/Game.hpp"

#include <algorithm>
#include <cstdint>
#include <string>

namespace tle {

namespace {

std::string ResolveAssetPath(const std::string& relative) {
    if (FileExists(relative.c_str())) {
        return relative;
    }
    const std::string nearExe = std::string(GetApplicationDirectory()) + relative;
    if (FileExists(nearExe.c_str())) {
        return nearExe;
    }
    return relative;
}

} // namespace

int Game::Run(bool smokeTest) {
    if (!Initialize()) {
        Shutdown();
        return 1;
    }

    if (smokeTest) {
        level_.SetSeed(42u);
        level_.StartNewGame();
        for (int frame = 0; frame < 2; ++frame) {
            const float timeSec = static_cast<float>(GetTime());
            const Camera3D cam = renderer_.BuildPlayerCamera(level_, timeSec);
            BeginDrawing();
            renderer_.RenderWorld(level_, assets_, timeSec);
            hud_.DrawPlayingHud(level_, cam, timeSec);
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
            case ScreenState::Menu: UpdateMenu(); break;
            case ScreenState::Practice:
            case ScreenState::Leaderboard:
            case ScreenState::GameHistory:
            case ScreenState::Controls:
            case ScreenState::Settings: UpdateSimpleBackScreen(); break;
            case ScreenState::Playing: UpdatePlaying(dt); break;
            case ScreenState::Paused: UpdatePaused(); break;
            case ScreenState::Victory:
            case ScreenState::GameOver: UpdateEndScreen(); break;
        }

        BeginDrawing();
        switch (screen_) {
            case ScreenState::Menu: DrawMenu(); break;
            case ScreenState::Practice: DrawPractice(); break;
            case ScreenState::Leaderboard: DrawLeaderboard(); break;
            case ScreenState::GameHistory: DrawGameHistory(); break;
            case ScreenState::Controls: DrawControls(); break;
            case ScreenState::Settings: DrawSettings(); break;
            case ScreenState::Playing: {
                const Camera3D cam = renderer_.BuildPlayerCamera(level_, timeSec);
                renderer_.RenderWorld(level_, assets_, timeSec);
                hud_.DrawPlayingHud(level_, cam, timeSec);
                break;
            }
            case ScreenState::Paused:
                renderer_.RenderWorld(level_, assets_, timeSec);
                DrawPaused();
                break;
            case ScreenState::Victory: DrawEndScreen(true); break;
            case ScreenState::GameOver: DrawEndScreen(false); break;
        }
        EndDrawing();
    }

    Shutdown();
    return 0;
}

bool Game::Initialize() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(1280, 720, "THE LAST EQUATION - 3D Horror Escape");
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    questionsPath_ = ResolveAssetPath("assets/questions.txt");
    saveRecord_ = SaveManager::Load(savePath_);
    SaveManager::LoadHistory(historyPath_, sessionHistory_);
    leaderboardEntries_ = SaveManager::LoadLeaderboard(leaderboardPath_, &leaderboardBst_);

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

    if (level_.LoadQuestionsFromFile(questionsPath_)) {
        TraceLog(LOG_INFO, "Loaded %d questions from %s", level_.LoadedQuestionCount(), questionsPath_.c_str());
    } else {
        TraceLog(LOG_WARNING, "questions.txt not found (%s); using procedural math generator.", questionsPath_.c_str());
    }

    level_.StartNewGame();
    InitPracticeMode();
    return true;
}

void Game::Shutdown() {
    EnableCursor();
    audio_.Shutdown();
    renderer_.Shutdown();
    assets_.UnloadAll();
    if (IsWindowReady()) {
        CloseWindow();
    }
}

void Game::InitPracticeMode() {
    practiceCircle_.Clear();
    QuestionManager qm;
    qm.Seed(2026u);
    qm.LoadFromFile(questionsPath_);
    for (int s = 1; s <= LevelManager::kTotalStages; ++s) {
        Question q = qm.GetQuestionForStage(s + 5);
        q.stage = s;
        practiceCircle_.Insert(q);
    }
    practiceAnswered_ = 0;
    practiceCorrect_ = 0;
    practiceFeedback_.clear();
}

void Game::StartNewRun() {
    level_.SetSeed(static_cast<std::uint32_t>(GetTime() * 1000.0) + 1337u);
    level_.StartNewGame();
    screen_ = ScreenState::Playing;
    DisableCursor();
}

void Game::SaveProgress(bool escaped) {
    SaveManager::RecordRun(saveRecord_, level_.CurrentStage(), level_.StagesCompleted(),
                           escaped, level_.ElapsedTime());
    SaveManager::Save(savePath_, saveRecord_);

    const int score = level_.CalculateScore();
    const int nextId = sessionHistory_.Size() + 1;
    ds::SessionRecord sRec{};
    sRec.sessionId = nextId;
    sRec.playerName = "Player_" + std::to_string(nextId);
    sRec.stagesCompleted = level_.StagesCompleted();
    sRec.elapsedTimeSeconds = level_.ElapsedTime();
    sRec.escaped = escaped;
    sRec.score = score;
    sessionHistory_.InsertAtEnd(sRec);
    sessionHistory_.ResetCursorToLast();
    SaveManager::SaveHistory(historyPath_, sessionHistory_);

    ds::LeaderboardEntry lbEntry{};
    lbEntry.playerName = sRec.playerName;
    lbEntry.stagesCompleted = level_.StagesCompleted();
    lbEntry.elapsedTimeSeconds = level_.ElapsedTime();
    lbEntry.score = score;
    leaderboardEntries_.push_back(lbEntry);
    leaderboardBst_.Insert(lbEntry);
    ds::SortLeaderboard(leaderboardEntries_, sortAlgo_, sortCriteria_);
    SaveManager::SaveLeaderboard(leaderboardPath_, leaderboardEntries_);
}

void Game::UpdateMenu() {
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ONE)) {
        StartNewRun();
    } else if (IsKeyPressed(KEY_TWO)) {
        InitPracticeMode();
        screen_ = ScreenState::Practice;
    } else if (IsKeyPressed(KEY_THREE)) {
        ds::SortLeaderboard(leaderboardEntries_, sortAlgo_, sortCriteria_);
        screen_ = ScreenState::Leaderboard;
    } else if (IsKeyPressed(KEY_FOUR)) {
        sessionHistory_.ResetCursorToLast();
        screen_ = ScreenState::GameHistory;
    } else if (IsKeyPressed(KEY_ESCAPE)) {
        shouldQuit_ = true;
    }
}

void Game::UpdateSimpleBackScreen() {
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE)) {
        screen_ = ScreenState::Menu;
    }
}

void Game::UpdatePlaying(float dt) {
    if (IsKeyPressed(KEY_ESCAPE)) {
        screen_ = ScreenState::Paused;
        audio_.StopLoops();
        EnableCursor();
        return;
    }

    const Vector2 mouseDelta = GetMouseDelta();
    PlayerInput input{};
    if (IsKeyDown(KEY_W)) input.moveForward += 1.0f;
    if (IsKeyDown(KEY_S)) input.moveForward -= 1.0f;
    if (IsKeyDown(KEY_D)) input.moveRight += 1.0f;
    if (IsKeyDown(KEY_A)) input.moveRight -= 1.0f;
    input.lookDeltaX = mouseDelta.x * mouseSensitivity_;
    input.lookDeltaY = mouseDelta.y * mouseSensitivity_;
    input.sprint = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    input.toggleFlashlight = IsKeyPressed(KEY_F);

    const bool interactPressed = IsKeyPressed(KEY_E) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    const StepEvents events = level_.Step(input, interactPressed, dt);

    const bool inHaunted = (level_.Outcome() == GameOutcome::TrappedInHauntedRoom);
    audio_.Update(events, inHaunted, dt);

    if (events.caught || level_.Outcome() == GameOutcome::Caught) {
        SaveProgress(false);
        screen_ = ScreenState::GameOver;
        EnableCursor();
    } else if (events.escaped || level_.Outcome() == GameOutcome::Escaped) {
        SaveProgress(true);
        audio_.StopLoops();
        screen_ = ScreenState::Victory;
        EnableCursor();
    }
}

void Game::UpdatePaused() {
    if (IsKeyPressed(KEY_ESCAPE)) {
        screen_ = ScreenState::Playing;
        DisableCursor();
    }
}

void Game::UpdateEndScreen() {
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_R)) {
        StartNewRun();
    } else if (IsKeyPressed(KEY_ESCAPE)) {
        screen_ = ScreenState::Menu;
    }
}

bool Game::DrawButton(Rectangle bounds, const char* label, int fontSize) const {
    const Vector2 mouse = GetMousePosition();
    const bool hovered = CheckCollisionPointRec(mouse, bounds);
    const Color bg = hovered ? Color{95, 22, 34, 240} : Color{32, 22, 30, 220};
    const Color border = hovered ? Color{235, 70, 85, 255} : Color{125, 85, 95, 220};

    DrawRectangleRec(bounds, bg);
    DrawRectangleLinesEx(bounds, 2.0f, border);

    const int tw = MeasureText(label, fontSize);
    DrawText(label,
             static_cast<int>(bounds.x + bounds.width * 0.5f) - tw / 2,
             static_cast<int>(bounds.y + bounds.height * 0.5f) - fontSize / 2,
             fontSize, RAYWHITE);

    return hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

void Game::DrawMenu() {
    const int sw = GetScreenWidth();
    const int sh = GetScreenHeight();
    ClearBackground(Color{8, 6, 11, 255});

    const char* title = "THE LAST EQUATION";
    DrawText(title, sw / 2 - MeasureText(title, 60) / 2, sh / 12, 60, Color{215, 32, 46, 255});

    const char* sub = "3D FIRST-PERSON MATHEMATICS HORROR ESCAPE";
    DrawText(sub, sw / 2 - MeasureText(sub, 18) / 2, sh / 12 + 68, 18, Color{190, 175, 185, 255});

    const int boxW = 640;
    const int boxH = 86;
    const int boxX = sw / 2 - boxW / 2;
    const int boxY = sh / 12 + 104;
    DrawRectangle(boxX, boxY, boxW, boxH, Color{18, 15, 22, 230});
    DrawRectangleLines(boxX, boxY, boxW, boxH, Color{95, 60, 75, 220});
    DrawText("Open Door A, B, or C and walk inside. Choose wrong... and face what waits.",
             boxX + 20, boxY + 16, 16, Color{235, 95, 105, 255});
    const char* bestStr = TextFormat("BEST: %d/%d Stages  |  Escapes: %d  |  Sessions: %d",
                                     saveRecord_.bestCompletedChallenges, LevelManager::kTotalStages,
                                     saveRecord_.totalEscapes, sessionHistory_.Size());
    DrawText(bestStr, boxX + 20, boxY + 48, 16, Color{165, 225, 185, 255});

    const float btnX = static_cast<float>(sw / 2 - 140);
    float btnY = static_cast<float>(boxY + boxH + 22);
    const float stepY = 48.0f;

    if (DrawButton(Rectangle{btnX, btnY, 280, 42}, "PLAY GAME")) {
        StartNewRun();
    }
    btnY += stepY;
    if (DrawButton(Rectangle{btnX, btnY, 280, 42}, "PRACTICE MODE")) {
        InitPracticeMode();
        screen_ = ScreenState::Practice;
    }
    btnY += stepY;
    if (DrawButton(Rectangle{btnX, btnY, 280, 42}, "LEADERBOARD")) {
        ds::SortLeaderboard(leaderboardEntries_, sortAlgo_, sortCriteria_);
        screen_ = ScreenState::Leaderboard;
    }
    btnY += stepY;
    if (DrawButton(Rectangle{btnX, btnY, 280, 42}, "GAME HISTORY")) {
        sessionHistory_.ResetCursorToLast();
        screen_ = ScreenState::GameHistory;
    }
    btnY += stepY;
    if (DrawButton(Rectangle{btnX, btnY, 280, 42}, "CONTROLS")) {
        screen_ = ScreenState::Controls;
    }
    btnY += stepY;
    if (DrawButton(Rectangle{btnX, btnY, 280, 42}, "SETTINGS")) {
        screen_ = ScreenState::Settings;
    }
    btnY += stepY;
    if (DrawButton(Rectangle{btnX, btnY, 280, 42}, "EXIT")) {
        shouldQuit_ = true;
    }
}

void Game::DrawPractice() {
    const int sw = GetScreenWidth();
    const int sh = GetScreenHeight();
    ClearBackground(Color{9, 10, 16, 255});

    const char* title = "PRACTICE MODE (CIRCULAR LINKED LIST)";
    DrawText(title, sw / 2 - MeasureText(title, 34) / 2, 42, 34, Color{235, 190, 95, 255});

    const char* sub = "Safe practice without ghosts. Questions loop infinitely around the Circular Linked List.";
    DrawText(sub, sw / 2 - MeasureText(sub, 16) / 2, 86, 16, LIGHTGRAY);

    const Question* q = practiceCircle_.Current();
    const int boxW = 680;
    const int boxH = 290;
    const int boxX = sw / 2 - boxW / 2;
    const int boxY = 135;
    DrawRectangle(boxX, boxY, boxW, boxH, Color{18, 16, 24, 235});
    DrawRectangleLines(boxX, boxY, boxW, boxH, Color{110, 85, 95, 220});

    if (q != nullptr) {
        DrawText(TextFormat("Stage %d Question  |  Score: %d / %d", q->stage, practiceCorrect_, practiceAnswered_),
                 boxX + 24, boxY + 20, 18, Color{165, 225, 185, 255});
        DrawText(q->prompt.c_str(), sw / 2 - MeasureText(q->prompt.c_str(), 36) / 2, boxY + 64, 36, RAYWHITE);

        for (int i = 0; i < 3; ++i) {
            const float bx = static_cast<float>(boxX + 45 + i * 205);
            const float by = static_cast<float>(boxY + 140);
            const char* label = TextFormat("%c: %s", static_cast<char>('A' + i), q->choices[static_cast<std::size_t>(i)].c_str());
            if (DrawButton(Rectangle{bx, by, 180, 52}, label, 20)) {
                ++practiceAnswered_;
                if (i == q->correctIndex) {
                    ++practiceCorrect_;
                    practiceFeedback_ = "Correct! Moving to next node in Circular Linked List.";
                    practiceFeedbackCorrect_ = true;
                } else {
                    practiceFeedback_ = "Incorrect! Correct answer was " + q->correctAnswer + ".";
                    practiceFeedbackCorrect_ = false;
                }
                practiceCircle_.AdvanceNext();
            }
        }

        if (!practiceFeedback_.empty()) {
            const Color fc = practiceFeedbackCorrect_ ? Color{120, 245, 150, 255} : Color{240, 90, 95, 255};
            DrawText(practiceFeedback_.c_str(),
                     sw / 2 - MeasureText(practiceFeedback_.c_str(), 18) / 2,
                     boxY + 225, 18, fc);
        }
    }

    if (DrawButton(Rectangle{static_cast<float>(sw / 2 - 220), static_cast<float>(sh - 95), 200, 44}, "SKIP / NEXT", 18)) {
        practiceCircle_.AdvanceNext();
        practiceFeedback_.clear();
    }
    if (DrawButton(Rectangle{static_cast<float>(sw / 2 + 20), static_cast<float>(sh - 95), 200, 44}, "RETURN TO MENU", 18)) {
        screen_ = ScreenState::Menu;
    }
}

void Game::DrawLeaderboard() {
    const int sw = GetScreenWidth();
    const int sh = GetScreenHeight();
    ClearBackground(Color{8, 7, 12, 255});

    const char* title = "LEADERBOARD (MANUAL SORTING & BST)";
    DrawText(title, sw / 2 - MeasureText(title, 34) / 2, 28, 34, Color{215, 32, 46, 255});

    // Sort Algorithm selector
    const int topY = 78;
    const char* algoNames[3] = {"Bubble Sort", "Selection Sort", "Insertion Sort"};
    for (int i = 0; i < 3; ++i) {
        const auto kind = static_cast<ds::SortAlgorithmKind>(i);
        const char* lbl = (sortAlgo_ == kind) ? TextFormat("[%s]", algoNames[i]) : algoNames[i];
        if (DrawButton(Rectangle{static_cast<float>(sw / 2 - 330 + i * 225), static_cast<float>(topY), 210, 36}, lbl, 16)) {
            sortAlgo_ = kind;
            ds::SortLeaderboard(leaderboardEntries_, sortAlgo_, sortCriteria_);
        }
    }

    // Sort Criteria & BST View selector
    const int row2Y = 124;
    const char* critNames[3] = {"Stages + Time", "Fastest Time", "Highest Score"};
    for (int i = 0; i < 3; ++i) {
        const auto crit = static_cast<ds::SortCriteria>(i);
        const char* lbl = (sortCriteria_ == crit) ? TextFormat("[%s]", critNames[i]) : critNames[i];
        if (DrawButton(Rectangle{static_cast<float>(sw / 2 - 330 + i * 225), static_cast<float>(row2Y), 210, 36}, lbl, 16)) {
            sortCriteria_ = crit;
            bstTraversalMode_ = 0;
            ds::SortLeaderboard(leaderboardEntries_, sortAlgo_, sortCriteria_);
        }
    }

    const int row3Y = 170;
    const char* viewNames[4] = {"Sorted Table", "BST Inorder", "BST Preorder", "BST Postorder"};
    for (int i = 0; i < 4; ++i) {
        const char* lbl = (bstTraversalMode_ == i) ? TextFormat("[%s]", viewNames[i]) : viewNames[i];
        if (DrawButton(Rectangle{static_cast<float>(sw / 2 - 350 + i * 178), static_cast<float>(row3Y), 168, 34}, lbl, 15)) {
            bstTraversalMode_ = i;
        }
    }

    // Display Box
    const int boxW = 740;
    const int boxH = 360;
    const int boxX = sw / 2 - boxW / 2;
    const int boxY = 216;
    DrawRectangle(boxX, boxY, boxW, boxH, Color{18, 15, 22, 235});
    DrawRectangleLines(boxX, boxY, boxW, boxH, Color{95, 60, 75, 220});

    std::vector<ds::LeaderboardEntry> shown;
    if (bstTraversalMode_ == 0) shown = leaderboardEntries_;
    else if (bstTraversalMode_ == 1) shown = leaderboardBst_.InorderTraversal();
    else if (bstTraversalMode_ == 2) shown = leaderboardBst_.PreorderTraversal();
    else shown = leaderboardBst_.PostorderTraversal();

    const auto* minE = leaderboardBst_.FindMinimum();
    const auto* maxE = leaderboardBst_.FindMaximum();
    if (minE && maxE) {
        DrawText(TextFormat("BST Min Score: %d (%s)   |   BST Max Score: %d (%s)",
                            minE->score, minE->playerName.c_str(), maxE->score, maxE->playerName.c_str()),
                 boxX + 20, boxY + 14, 16, Color{165, 225, 185, 255});
    } else {
        DrawText("No leaderboard records yet. Play a game to record your score!",
                 boxX + 20, boxY + 14, 16, GRAY);
    }

    const int maxRows = std::min<int>(static_cast<int>(shown.size()), 10);
    for (int i = 0; i < maxRows; ++i) {
        const auto& e = shown[static_cast<std::size_t>(i)];
        const char* line = TextFormat("#%d   %-12s   |   Stages: %d/5   |   Time: %.1fs   |   Score: %d",
                                      i + 1, e.playerName.c_str(), e.stagesCompleted, e.elapsedTimeSeconds, e.score);
        DrawText(line, boxX + 24, boxY + 48 + i * 29, 18, (i == 0 && bstTraversalMode_ == 0) ? GOLD : RAYWHITE);
    }

    if (DrawButton(Rectangle{static_cast<float>(sw / 2 - 130), static_cast<float>(sh - 80), 260, 44}, "RETURN TO MENU", 18)) {
        screen_ = ScreenState::Menu;
    }
}

void Game::DrawGameHistory() {
    const int sw = GetScreenWidth();
    const int sh = GetScreenHeight();
    ClearBackground(Color{8, 7, 12, 255});

    const char* title = "GAME HISTORY (DOUBLY LINKED LIST)";
    DrawText(title, sw / 2 - MeasureText(title, 34) / 2, 36, 34, Color{215, 32, 46, 255});

    const int boxW = 680;
    const int boxH = 250;
    const int boxX = sw / 2 - boxW / 2;
    const int boxY = 110;
    DrawRectangle(boxX, boxY, boxW, boxH, Color{18, 15, 22, 235});
    DrawRectangleLines(boxX, boxY, boxW, boxH, Color{95, 60, 75, 220});

    const ds::SessionRecord* cur = sessionHistory_.Current();
    if (cur == nullptr) {
        DrawText("No previous sessions recorded yet.", boxX + 40, boxY + 105, 22, LIGHTGRAY);
    } else {
        DrawText(TextFormat("Session #%d  (%d total in DLL)", cur->sessionId, sessionHistory_.Size()),
                 boxX + 32, boxY + 28, 22, GOLD);
        DrawText(TextFormat("Player: %s", cur->playerName.c_str()), boxX + 32, boxY + 70, 20, RAYWHITE);
        DrawText(TextFormat("Outcome: %s", cur->escaped ? "ESCAPED (VICTORY)" : "CAUGHT BY GHOST (GAME OVER)"),
                 boxX + 32, boxY + 104, 20, cur->escaped ? Color{120, 245, 145, 255} : Color{235, 80, 90, 255});
        DrawText(TextFormat("Stages Completed: %d / 5", cur->stagesCompleted), boxX + 32, boxY + 138, 20, LIGHTGRAY);
        DrawText(TextFormat("Time: %.1f s   |   Score: %d", cur->elapsedTimeSeconds, cur->score),
                 boxX + 32, boxY + 172, 20, LIGHTGRAY);
    }

    // DLL Previous / Next traversal buttons
    if (DrawButton(Rectangle{static_cast<float>(sw / 2 - 280), static_cast<float>(boxY + boxH + 24), 250, 44}, "<< PREVIOUS (DLL)", 18)) {
        sessionHistory_.MovePrev();
    }
    if (DrawButton(Rectangle{static_cast<float>(sw / 2 + 30), static_cast<float>(boxY + boxH + 24), 250, 44}, "NEXT (DLL) >>", 18)) {
        sessionHistory_.MoveNext();
    }

    if (DrawButton(Rectangle{static_cast<float>(sw / 2 - 130), static_cast<float>(sh - 90), 260, 44}, "RETURN TO MENU", 18)) {
        screen_ = ScreenState::Menu;
    }
}

void Game::DrawControls() {
    const int sw = GetScreenWidth();
    const int sh = GetScreenHeight();
    ClearBackground(Color{8, 6, 11, 255});

    const char* title = "CONTROLS";
    DrawText(title, sw / 2 - MeasureText(title, 48) / 2, sh / 8, 48, Color{215, 32, 46, 255});

    const int boxW = 600;
    const int boxH = 240;
    const int boxX = sw / 2 - boxW / 2;
    const int boxY = sh / 2 - 120;
    DrawRectangle(boxX, boxY, boxW, boxH, Color{18, 15, 22, 235});
    DrawRectangleLines(boxX, boxY, boxW, boxH, Color{95, 60, 75, 220});

    DrawText("W, A, S, D : Move", boxX + 32, boxY + 28, 20, LIGHTGRAY);
    DrawText("Mouse : Look around", boxX + 32, boxY + 62, 20, LIGHTGRAY);
    DrawText("E / Left Click : Open Door A, B, or C", boxX + 32, boxY + 96, 20, GOLD);
    DrawText("F : Toggle Flashlight", boxX + 32, boxY + 130, 20, LIGHTGRAY);
    DrawText("Shift : Sprint", boxX + 32, boxY + 164, 20, LIGHTGRAY);
    DrawText("Escape : Pause Game", boxX + 32, boxY + 198, 20, LIGHTGRAY);

    if (DrawButton(Rectangle{static_cast<float>(sw / 2 - 130), static_cast<float>(boxY + boxH + 28), 260, 46}, "RETURN TO MENU")) {
        screen_ = ScreenState::Menu;
    }
}

void Game::DrawSettings() {
    const int sw = GetScreenWidth();
    const int sh = GetScreenHeight();
    ClearBackground(Color{8, 6, 11, 255});

    const char* title = "SETTINGS";
    DrawText(title, sw / 2 - MeasureText(title, 48) / 2, sh / 8, 48, Color{215, 32, 46, 255});

    const int boxW = 560;
    const int boxH = 190;
    const int boxX = sw / 2 - boxW / 2;
    const int boxY = sh / 2 - 95;
    DrawRectangle(boxX, boxY, boxW, boxH, Color{18, 15, 22, 235});
    DrawRectangleLines(boxX, boxY, boxW, boxH, Color{95, 60, 75, 220});

    const int volPct = static_cast<int>(audio_.MasterVolumeLevel() * 100.0f + 0.5f);
    DrawText(TextFormat("Master Volume: %d%%", volPct), boxX + 30, boxY + 38, 22, RAYWHITE);
    if (DrawButton(Rectangle{static_cast<float>(boxX + 360), static_cast<float>(boxY + 28), 64, 40}, "-")) {
        audio_.SetMasterVolumeLevel(audio_.MasterVolumeLevel() - 0.1f);
    }
    if (DrawButton(Rectangle{static_cast<float>(boxX + 440), static_cast<float>(boxY + 28), 64, 40}, "+")) {
        audio_.SetMasterVolumeLevel(audio_.MasterVolumeLevel() + 0.1f);
    }

    const int sensPct = static_cast<int>((mouseSensitivity_ / 0.0024f) * 100.0f + 0.5f);
    DrawText(TextFormat("Mouse Sensitivity: %d%%", sensPct), boxX + 30, boxY + 114, 22, RAYWHITE);
    if (DrawButton(Rectangle{static_cast<float>(boxX + 360), static_cast<float>(boxY + 104), 64, 40}, "-")) {
        mouseSensitivity_ = std::max(0.0008f, mouseSensitivity_ - 0.0004f);
    }
    if (DrawButton(Rectangle{static_cast<float>(boxX + 440), static_cast<float>(boxY + 104), 64, 40}, "+")) {
        mouseSensitivity_ = std::min(0.0060f, mouseSensitivity_ + 0.0004f);
    }

    if (DrawButton(Rectangle{static_cast<float>(sw / 2 - 130), static_cast<float>(boxY + boxH + 28), 260, 46}, "RETURN TO MENU")) {
        screen_ = ScreenState::Menu;
    }
}

void Game::DrawPaused() {
    const int sw = GetScreenWidth();
    const int sh = GetScreenHeight();
    DrawRectangle(0, 0, sw, sh, Color{4, 4, 8, 185});

    const char* title = "PAUSED";
    DrawText(title, sw / 2 - MeasureText(title, 54) / 2, sh / 4, 54, RAYWHITE);

    if (DrawButton(Rectangle{static_cast<float>(sw / 2 - 130), static_cast<float>(sh / 2 - 30), 260, 48}, "RESUME")) {
        screen_ = ScreenState::Playing;
        DisableCursor();
    }
    if (DrawButton(Rectangle{static_cast<float>(sw / 2 - 130), static_cast<float>(sh / 2 + 32), 260, 48}, "RESTART")) {
        StartNewRun();
    }
    if (DrawButton(Rectangle{static_cast<float>(sw / 2 - 130), static_cast<float>(sh / 2 + 94), 260, 48}, "RETURN TO MENU")) {
        screen_ = ScreenState::Menu;
    }
}

void Game::DrawEndScreen(bool victory) {
    const int sw = GetScreenWidth();
    const int sh = GetScreenHeight();
    ClearBackground(victory ? Color{8, 18, 14, 255} : Color{22, 5, 8, 255});

    const char* title = victory ? "YOU ESCAPED!" : "GAME OVER";
    const Color titleColor = victory ? Color{110, 245, 145, 255} : Color{230, 30, 40, 255};
    DrawText(title, sw / 2 - MeasureText(title, 58) / 2, 40, 58, titleColor);

    const char* msg = victory
        ? "You solved all 5 equations and escaped the haunted house."
        : "You chose the wrong door... The ghost has caught you.";
    DrawText(msg, sw / 2 - MeasureText(msg, 20) / 2, 108, 20, Color{235, 215, 215, 255});

    const char* stats = TextFormat("Completed: %d / %d   |   Time: %.1f s   |   Score: %d   |   Best: %d / %d",
                                   level_.StagesCompleted(), LevelManager::kTotalStages,
                                   level_.ElapsedTime(), level_.CalculateScore(),
                                   saveRecord_.bestCompletedChallenges, LevelManager::kTotalStages);
    DrawText(stats, sw / 2 - MeasureText(stats, 20) / 2, 142, 20, RAYWHITE);

    // Show Stack (reverse completed stages) and SLL (Question History) summary
    const int boxW = 740;
    const int boxH = 260;
    const int boxX = sw / 2 - boxW / 2;
    const int boxY = 180;
    DrawRectangle(boxX, boxY, boxW, boxH, Color{18, 14, 22, 225});
    DrawRectangleLines(boxX, boxY, boxW, boxH, Color{100, 70, 80, 220});

    const auto revStages = level_.CompletedStagesStack().ToReverseOrderVector();
    std::string stackStr = "Completed Stack (Reverse LIFO): ";
    if (revStages.empty()) {
        stackStr += "None";
    } else {
        for (std::size_t i = 0; i < revStages.size(); ++i) {
            if (i > 0) stackStr += " -> ";
            stackStr += "S" + std::to_string(revStages[i]);
        }
    }
    DrawText(stackStr.c_str(), boxX + 20, boxY + 14, 16, GOLD);

    DrawText("Question History (Singly Linked List):", boxX + 20, boxY + 42, 16, Color{180, 225, 195, 255});
    const auto hist = level_.GetQuestionHistory().ToVector();
    const int startIdx = std::max(0, static_cast<int>(hist.size()) - 6);
    int row = 0;
    for (int i = startIdx; i < static_cast<int>(hist.size()); ++i) {
        const auto& h = hist[static_cast<std::size_t>(i)];
        const char* line = TextFormat("Stage %d: %s  |  You: %s  |  Ans: %s  [%s]",
                                      h.stageNumber, h.question.c_str(), h.playerAnswer.c_str(),
                                      h.correctAnswer.c_str(), h.isCorrect ? "OK" : "WRONG");
        DrawText(line, boxX + 24, boxY + 70 + row * 28, 16,
                 h.isCorrect ? Color{150, 240, 170, 255} : Color{240, 110, 115, 255});
        ++row;
    }

    const char* primary = victory ? "PLAY AGAIN" : "RESTART";
    if (DrawButton(Rectangle{static_cast<float>(sw / 2 - 270), static_cast<float>(sh - 95), 250, 48}, primary)) {
        StartNewRun();
    }
    if (DrawButton(Rectangle{static_cast<float>(sw / 2 + 20), static_cast<float>(sh - 95), 250, 48}, "RETURN TO MENU")) {
        screen_ = ScreenState::Menu;
    }
}

} // namespace tle
