# REPORT.md — Testing, Limitations & Team Responsibilities

## Build & Automated Test Results

- **Build Command:** `cmake --build build`
  - Result: **Passed** (0 errors, 0 warnings with `-Wall -Wextra -Wpedantic`).
- **Unit Test Suite (`EyesCoreTests` via `ctest --test-dir build --output-on-failure`):**
  - `TestMapParsingAndCounts` — Passed
  - `TestWallAndDoorCollision` — Passed
  - `TestAStarPathfindingAroundWalls` — Passed
  - `TestKrasueAIStatesAndCatch` — Passed
  - `TestGameProgressionLootEyeAndEscape` — Passed
  - `TestMathQuizAllTenStagesAndRandomization` — Passed (all 10 stages, distinct choices, randomized positions)
  - `TestTenStageMathDoorProgressionAndConsequence` — Passed (wrong door triggers `Caught` + `WasWrongDoorDeath()`, repeated interactions blocked, all 10 stages reachable, `Reset()` restores Stage 1)
  - `TestQuestionManagerFileLoadingAndSaveData` — Passed (`assets/questions.txt` loads 30 questions with 0 invalid lines; missing file fallback works; `savegame.txt` round-trip verified)
- **Graphics & Audio Smoke Test (`.\build\eyes_horror.exe --smoke-test`):**
  - Result: **Passed** (`Loaded 30 questions from assets/questions.txt`, `SMOKE_TEST_OK`).

## Manual Gameplay Tests Recommended

Because automated tests run headless simulation and a 2-frame smoke render, please manually verify in interactive play:
1. Main Menu (`Play`, `Controls`, `Exit`), Pause (`ESC`), and Restart flow.
2. Walking through the mansion with `WASD` + `Mouse`, toggling Flashlight (`F`), and using Eye Runes (`Q`).
3. Choosing a wrong door (`A/B/C`) and observing the 1.25s jumpscare + Game Over screen.
4. Completing all 10 stages and escaping through the Exit Door to see the Victory screen and updated `savegame.txt`.

## Known Limitations

- Door answer badges (`DOOR A/B/C`) are rendered as crisp 3D-projected HUD overlays rather than baked 3D mesh textures so all equations remain readable in dark corridors.
- Audio cues are procedurally synthesized in `AudioSystem` rather than loaded from external `.wav`/`.ogg` files, keeping the build self-contained.

## Suggested Team Responsibilities (2 CADT Students)

- **Student 1 (Core Simulation & File I/O):** `QuestionManager`, `MathQuiz`, `SaveData`, `GameSimulation`, `WorldMap`, `KrasueAI`, and `tests/test_main.cpp`.
- **Student 2 (UI, 3D Rendering & Audio):** `GameApp` (menus/screens), `HudRenderer` (3D door labels, HUD), `Renderer3D`, `AudioSystem`, `assets/questions.txt` curation, and manual playtesting.
