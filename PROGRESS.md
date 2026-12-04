# PROGRESS.md — Development Log

## Baseline Audit
- Existing project copied from `../cpppro` into `The last equation` (leaving `../cpppro` untouched as backup).
- Git repository initialized on `master` with development work on branch `feat/the-last-equation`.
- Baseline build (`cmake -S . -B build -G Ninja` + `cmake --build build`) and `EyesCoreTests` verified passing.

## Implemented Updates
- **Mathematics & File I/O:**
  - Upgraded `MathQuestion` to string-based choices supporting integers, negative numbers, and fractions.
  - Added `QuestionSource` interface, 10-tier `MathQuiz`, `QuestionManager` (`assets/questions.txt` with 30 validated questions), and `SaveManager` (`savegame.txt`).
- **Three-Door Horror Rules:**
  - Updated `StageDoorOption` with `A`, `B`, `C` labels.
  - Updated `GameSimulation::Step` so incorrect doors trigger the ghost jumpscare and Game Over (`WasWrongDoorDeath()`), while correct doors open, advance stages, and unlock the Exit Door after Stage 10.
- **UI & Screens:**
  - Updated `GameApp` title to **THE LAST EQUATION**, added `Controls` screen, `Play / Controls / Exit` menu buttons, `Restart / Return to Menu` Game Over buttons, and `Completed Challenges: 10/10` Victory screen.
  - Updated `HudRenderer` to display `DOOR A / B / C : <answer>` badges and `STAGE X / 10`.
