# EYES: The Horror Game — Math Door Edition (C++20 + raylib 6.0)

A first-person 3D low-poly survival horror game built in **C++20** with **raylib 6.0** and **CMake + Ninja**.

## Gameplay Concept

You are trapped inside a dark abandoned mansion stalked by **Krasue** (a floating ghost head). To unlock the **Exit Door** and escape, you must survive her pursuit while completing **10 Mathematics Door Stages**:

1. **10 Progressive Stages:** Each stage displays a mathematics question (`Stage 1` through `Stage 10`), gradually increasing in difficulty:
   - Stages 1–2: Addition & subtraction
   - Stages 3–4: Larger 2-digit arithmetic & basic multiplication
   - Stages 5–6: Multiplication & exact division
   - Stages 7–8: Two-step order-of-operations (`a * b + c`, `a / b + c`)
   - Stages 9–10: Multi-step expressions & parentheses
2. **Three Selectable Doors per Stage:** Three doors in the mansion are marked with answer badges (`[ answer ]`). Exactly one door holds the correct answer in a randomized position.
3. **Horror Consequence on Wrong Door:** Choosing an incorrect door flashes the screen red, plays a horror sting, drains stamina, and **immediately alerts Krasue** to your position while generating a new question.
4. **Preserved Horror Mechanics:**
   - Active **Krasue AI** (`Patrol`, `Investigate`, `Chase`, `Search`) with **A\*** grid pathfinding and line-of-sight detection.
   - **Eye Runes (`Q` / Right-Click):** Peek through Krasue's eyes (`4.0s`) to see where she is before moving.
   - **Money Bags (`B`):** Bonus collectibles scattered throughout the mansion.
   - **Flashlight (`F`), Sprint/Stamina (`Shift`), Heartbeat & `RUN!` warning, and Jumpscare.**

## Controls

- `W A S D` — Move
- `Mouse` — Look around
- `Shift` — Sprint (uses stamina)
- `E` or `Left Click` — Choose Math Door / Open or Close normal doors / Collect Bags & Eye Runes / Escape at Exit
- `Q` or `Right Click` — Use Eye Rune (see through Krasue's eyes)
- `F` — Toggle Flashlight
- `M` — Toggle Minimap (highlights active Math Doors in yellow)
- `ESC` — Pause

## Build & Run (Windows)

```powershell
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
.\build\eyes_horror.exe
```
