# THE LAST EQUATION — C++ Survival Horror Game

A first-person 3D low-poly survival horror game built in **C++20** with **raylib 6.0** and **CMake + Ninja** by students at the **Cambodia Academy of Digital Technology (CADT)**.

## Gameplay Concept

You are trapped inside a dark, abandoned mansion stalked by **Krasue** (an active floating ghost). To unlock the **Exit Door** and escape, you must survive her pursuit while completing **10 Mathematics Door Challenges**:

1. **10 Progressive Stages:**
   - Stage 1: Basic addition
   - Stage 2: Basic subtraction
   - Stage 3: Multiplication
   - Stage 4: Division
   - Stage 5: Mixed arithmetic
   - Stage 6: Order of operations
   - Stage 7: Negative numbers
   - Stage 8: Fractions
   - Stage 9: Simple algebra
   - Stage 10: Final advanced equation
2. **Three-Door Puzzle System (Door A, Door B, Door C):**
   - Each stage marks three physical mansion doors with `DOOR A`, `DOOR B`, and `DOOR C` answer labels.
   - Exactly one door holds the correct answer in a randomized position.
3. **Horror Consequence on Wrong Door:**
   - Choosing an incorrect door immediately triggers the **ghost jumpscare**, plays the horror sound, and transitions to **Game Over**.
4. **Preserved Horror & Survival Mechanics:**
   - Active **Krasue AI** (`Patrol`, `Investigate`, `Chase`, `Search`) with **A\*** grid pathfinding and line-of-sight detection.
   - **Eye Runes (`Q` / Right-Click):** Peek through Krasue's eyes (`4.0s`) to locate her.
   - **Money Bags (`B`):** Bonus collectibles scattered throughout the mansion.
   - **Flashlight (`F`), Sprint/Stamina (`Shift`), Heartbeat & `RUN!` warning, Fog & Shader Lighting, and Jumpscare.**

## Controls

- `W A S D` — Move
- `Mouse` — Look around
- `Shift` — Sprint (uses stamina; creates noise)
- `E` or `Left Click` — Choose Door A / B / C, Open/Close normal doors, Collect Bags & Eye Runes, Escape at Exit
- `Q` or `Right Click` — Use Eye Rune (see through Krasue's eyes)
- `F` — Toggle Flashlight
- `M` — Toggle Minimap (highlights active Stage Doors in yellow)
- `ESC` — Pause / Return

## Build & Run (Windows)

```powershell
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
.\build\eyes_horror.exe
```

## Data Files

- `assets/questions.txt` — Pipe-delimited 10-stage question bank (`stage|prompt|choice0|choice1|choice2|correct_index`) with procedural fallback if missing.
- `savegame.txt` — Stores `highest_stage`, `best_completed`, `total_escapes`, and `best_time_seconds`.
