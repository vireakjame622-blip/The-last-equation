# TASKS.md — Development Checklist

- [x] **Phase 1:** Audit existing `../cpppro` project, copy safely into `The last equation`, initialize Git and `feat/the-last-equation` branch.
- [x] **Phase 2:** Implement `QuestionSource`, 10-stage `MathQuiz` (including negatives, fractions, algebra, advanced equations), `QuestionManager`, and `assets/questions.txt`.
- [x] **Phase 3:** Integrate `Door A / B / C` labels in `StageDoorOption`, `GameSimulation`, and `HudRenderer`.
- [x] **Phase 4:** Implement all 10 progressive challenge stages and Exit Door unlock after Stage 10.
- [x] **Phase 5:** Integrate Ghost AI (`KrasueAI`) and immediate jumpscare -> Game Over on wrong door selection.
- [x] **Phase 6:** Update Main Menu (`Play`, `Controls`, `Exit`), Controls screen, HUD stage/question display, Game Over, and Victory screens.
- [x] **Phase 7:** Implement `SaveManager` (`savegame.txt`) and graceful missing/invalid file handling.
- [x] **Phase 8:** Compile with CMake + Ninja, run `EyesCoreTests` via CTest, and run `eyes_horror.exe --smoke-test`.
- [x] **Phase 9:** Update `README.md`, `PROJECT.md`, `TASKS.md`, `PROGRESS.md`, and `REPORT.md`.
