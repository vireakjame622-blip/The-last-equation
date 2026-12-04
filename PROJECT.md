# PROJECT.md — Architecture & Design

## Overview

**The Last Equation** extends the existing C++20 + raylib 6.0 3D survival horror engine (`eyes_core` + `eyes_horror`) with a 10-stage mathematics three-door escape system, file-backed question loading, and persistent save progress while preserving all original horror systems.

## Preserved Existing Systems

- **3D Environment & Map (`WorldMap`, `mansion_floor1.txt`):** 25×21 mansion grid, wall/door collision, line-of-sight checks, smooth door animations.
- **Ghost AI (`KrasueAI`, `Pathfinder`):** Roaming patrol waypoints, noise investigation, line-of-sight chase, A\* grid pathfinding, `RUN!` warning, and catch detection.
- **Player Controller (`PlayerLogic`):** First-person camera, walking, sprinting, stamina drain/recovery, flashlight toggle, footstep triggers.
- **Horror Atmosphere (`Renderer3D`, `AssetManager`, `AudioSystem`, `horror.vs`/`horror.fs`):** Custom fog & flashlight cone shader, monster glow, flickering light under high threat, procedural horror audio, heartbeat, and jumpscare.
- **Collectibles & Abilities:** Money Bags and Eye Runes (`Through Her Eyes` 4-second vision).

## New & Updated Systems

- **Question System (`QuestionSource`, `MathQuiz`, `QuestionManager`):**
  - Polymorphic `QuestionSource` base class implemented by `MathQuiz` (10-stage procedural generator) and `QuestionManager` (`assets/questions.txt` loader with validation and Fisher-Yates choice randomization).
- **Three-Door Stage Mechanic (`GameSimulation`, `StageDoorOption`, `HudRenderer`):**
  - Marks 3 nearby doors as `Door A`, `Door B`, and `Door C` with 3D-projected in-world labels.
  - Correct door opens with door audio, increments `stagesCompleted_`, and advances to the next stage (or unlocks the Exit Door after Stage 10).
  - Incorrect door triggers immediate jumpscare (`WasWrongDoorDeath() == true`) and transitions to Game Over.
- **Persistent Save Data (`SaveManager`, `SaveRecord`):**
  - Reads/writes `savegame.txt` on startup and run completion.
- **Updated UI (`GameApp`, `HudRenderer`):**
  - Main Menu (`Play`, `Controls`, `Exit` + Best Record), Controls screen, Game Over (`Restart`, `Return to Menu`), Victory (`You Escaped!`, `Completed Challenges: 10/10`, `Play Again`, `Return to Menu`).

## C++ Concepts Demonstrated

- **Classes & Encapsulation:** `GameApp`, `GameSimulation`, `PlayerLogic`, `KrasueAI`, `WorldMap`, `QuestionManager`, `SaveManager`, `AudioSystem`.
- **Inheritance & Polymorphism:** `QuestionSource` abstract base class overridden by `MathQuiz` and `QuestionManager`.
- **STL Containers & Algorithms:** `std::vector`, `std::array`, `std::sort`, `std::clamp`, `std::gcd`.
- **File I/O:** `std::ifstream` / `std::ofstream` for `assets/questions.txt`, `assets/maps/mansion_floor1.txt`, and `savegame.txt`.
