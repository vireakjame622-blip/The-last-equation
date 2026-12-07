# THE LAST EQUATION — 3D First-Person Mathematics Horror Escape Game

A 3D first-person mathematics survival horror escape game built in **C++20** with **raylib 6.0** and **`g++`** by students at the **Cambodia Academy of Digital Technology (CADT)**.

## Gameplay Concept

You are trapped inside a dark, linear haunted house. To escape, you must survive **10 Mathematics Challenge Rooms**:

1. **Linear Haunted Environment:**
   - Starting Room & Dark Entry Corridor
   - **10 Challenge Rooms**, each with **3 physical wooden doors** (`Door A`, `Door B`, `Door C`)
   - **1 Safe Corridor** behind the correct door leading to the next stage
   - **2 Dark Haunted Rooms** behind the incorrect doors
   - **Final Escape Room** after Stage 10
2. **Incorrect Door — Main Horror Mechanic:**
   - Pressing `E` opens the door normally (no immediate jumpscare).
   - You see a dark room and physically walk inside.
   - The door slams shut behind you, the **Ghost** materializes in the dark, approaches, attacks with a scary animation & sound, and triggers **Game Over**.
3. **10 Progressive Mathematics Stages:**
   - Stage 1: Addition | Stage 2: Subtraction | Stage 3: Multiplication | Stage 4: Division | Stage 5: Mixed arithmetic
   - Stage 6: Order of operations | Stage 7: Negative numbers | Stage 8: Fractions | Stage 9: Algebra | Stage 10: Final equation

## Controls

- `W, A, S, D` — Move
- `Mouse` — Look around
- `E` / `Left Click` — Open Door A, B, or C
- `F` — Toggle Flashlight
- `Shift` — Sprint
- `ESC` — Pause

## Build & Run (Windows)

```powershell
.\build.bat
.\run_tests.bat
.\the_last_equation.exe
```
