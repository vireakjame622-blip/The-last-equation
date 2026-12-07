# REPORT.md — Verification & Results

## Build & Automated Test Results

- **Build (`cmake --build build`):** Passed (0 errors; `the_last_equation.exe` and `the_last_equation_tests.exe` built).
- **CTest (`ctest --test-dir build --output-on-failure`):**
  - `1/1 Test #1: TheLastEquationTests ............. Passed 0.04 sec`
  - `TestStageOneCorrectAndIncorrectDoorBehavior`: Verified Stage 1 has 3 doors, pressing `E` on an incorrect door opens it without spawning the ghost, walking inside slams the door shut, makes the ghost visible, approaches, attacks, and triggers `GameOutcome::Caught`.
  - `TestAllTenStagesAndFinalEscapeVictory`: Verified walking through all 10 stages via correct doors unlocks the Final Escape Room, reaching the Exit Gate triggers `GameOutcome::Escaped`, and `StartNewGame()` restarts cleanly at Stage 1.
  - `TestQuestionManagerAndSaveData`: Verified `assets/questions.txt` loads 30 questions (0 invalid lines), randomizes A/B/C positions, and `savegame.txt` saves/loads cleanly.
- **Executable Smoke Test (`.\build\the_last_equation.exe --smoke-test`):**
  - Passed (`Loaded 30 questions from assets/questions.txt`, `SMOKE_TEST_OK`).

## Remaining Items for Manual Verification
- Interactive playtesting of mouse look, Settings sliders (Volume & Sensitivity), visual pacing of the haunted-room door slam & ghost approach, and full 10-stage playthrough.
