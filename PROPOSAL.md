# The Last Equation – Project Proposal

**Institute of Digital Technology (IDT) — Cambodia Academy of Digital Technology (CADT)**  
**Course:** C++ Programming & Data Structures  
**Topic:** 3D First-Person Mathematics Survival Horror Escape Game  
**Lecturers:** Mr. BOU Channa & Mr. CHHUON MANITH  

## Team Members

| No. | Name |
| --- | --- |
| 1 | Virak Jame |
| 2 | Phon Hongly |

---

## 1. Project Overview

**The Last Equation** is a 3D first-person mathematics survival horror escape game written in **C++20** using **raylib 6.0**. Trapped inside a dark, abandoned haunted house, the player must navigate a linear path through a starting room, dark corridors, and **5 mathematics challenge rooms** to reach the final escape gate.

In each challenge room, a mathematics equation is displayed on screen alongside three physical wooden doors labeled **Door A**, **Door B**, and **Door C**. Only one door holds the correct answer and opens into a safe corridor leading to the next stage. The other two doors lead into dark haunted rooms—if the player chooses an incorrect door and walks inside, the door slams shut behind them, a ghost materializes in the darkness, approaches, and attacks, resulting in **Game Over**.

---

## 2. Objectives

- Build a complete, playable 3D first-person horror escape game using **C++20** and **object-oriented programming (OOP)**.
- Combine an atmospheric horror experience (dark corridors, flickering lanterns, flashlight, fog, and jumpscare) with mathematics problem-solving under pressure across **5 challenge stages**.
- Manually implement and integrate all **7 university Data Structures & Algorithms** into real gameplay: Singly Linked List, Doubly Linked List, Circular Linked List, Stack, Queue, Manual Sorting (Bubble, Selection, Insertion Sort), and Binary Search Tree.
- Apply core C++ concepts: **classes, objects, encapsulation, abstraction, inheritance, polymorphism, pointers, dynamic memory management, and file I/O**.

---

## 3. Gameplay Description

1. **Starting Room & Controls:** The player spawns at the entrance of a dark haunted house and explores in first-person using `W, A, S, D` to move, `Mouse` to look, `Shift` to sprint, `F` to toggle the flashlight, `E` (or Left Click) to open doors, and `ESC` to pause.
2. **5 Challenge Stages:** Each challenge room presents one mathematics question with three randomized door choices (`Door A`, `Door B`, `Door C`), progressing through five topics:
   - **Stage 1:** Order of Operations
   - **Stage 2:** Negative Numbers
   - **Stage 3:** Fractions
   - **Stage 4:** Simple Algebra
   - **Stage 5:** Final Advanced Equation
3. **Correct Door:** Opening and walking through the correct door leads into a safe, dimly lit corridor that advances the stage counter (`1/5` to `5/5`), dequeues the next question, and guides the player to the next challenge room.
4. **Incorrect Door (Main Horror Mechanic):** Opening an incorrect door reveals a dark room. Once the player physically walks inside, the door slams shut behind them, the ghost becomes visible, approaches, triggers a scary attack animation and horror sound, and transitions to the **Game Over** screen.
5. **Escape & Victory:** Completing all 5 stages unlocks the Final Escape Room, where reaching the exit gate triggers the **Victory** screen (`YOU ESCAPED!`).

---

## 4. Main Features

- First-person 3D movement (`WASD`, `Mouse`, `Shift` sprint with stamina, smooth wall/door collision)
- Linear 5-stage haunted house (Starting Room, 5 Challenge Rooms, 3 physical doors per room, Safe Corridors, Haunted Rooms, Final Escape Room)
- In-world 3D-projected `Door A / B / C` answer labels and top-center question HUD
- Delayed haunted-room ghost encounter (door slam → ghost appearance → approach → jumpscare attack)
- Custom GLSL fog and flashlight spotlight shader (`horror.vs` / `horror.fs`), flickering wall lanterns, and procedural horror audio
- Complete Horror Menu: **Play Game**, **Practice Mode**, **Leaderboard**, **Game History**, **Controls**, **Settings**, and **Exit**
- Game states: **Playing**, **Paused**, **Game Over** (`Restart`, `Return to Menu`), and **Victory** (`Play Again`, `Return to Menu`)
- File-based storage (`assets/questions.txt`, `savegame.txt`, `history.txt`, `leaderboard.txt`)

---

## 5. Technology and Tools

- **Language:** C++20
- **Graphics, Window, Input & Audio Library:** raylib 6.0 (OpenGL 3.3, 3D camera, models, shaders, HUD, miniaudio)
- **Compiler & Scripts:** GCC / `g++` (MinGW-w64 static build via `build.bat`, `run_tests.bat`, `run_game.bat`) / VS Code
- **Version Control:** Git

---

## 6. Program Design (OOP)

| Class | Responsibility |
| --- | --- |
| `Entity` | Abstract base class for 3D actors (`position`, `yaw`, `Update()`) |
| `Player` | Inherits `Entity`; handles first-person camera, movement, sprint/stamina, flashlight, and collision |
| `Ghost` | Inherits `Entity`; manages haunted-room state (`Hidden`, `Appearing`, `Approaching`, `Attacking`, `Done`) |
| `Door` | Physical 3D door with `A/B/C` label, answer text, swing/slam animation, collider, and entry trigger |
| `Room` | Architectural room/corridor bounds, wall colliders, dark-room flag, and wall lanterns |
| `Question` & `QuestionSource` | Question data struct and polymorphic interface implemented by `QuestionManager` and `ProceduralQuestionSource` |
| `QuestionManager` | Loads and validates `assets/questions.txt`, randomizes answer positions, and provides fallback generation |
| `LevelManager` | Builds the linear 5-stage haunted house, manages `Queue`, `Stack`, `QuestionHistory`, and haunted-room traps |
| `SaveManager` | Reads and writes persistent player records (`savegame.txt`, `history.txt`, `leaderboard.txt`) |
| `Game` | Main loop, menus, Practice Mode, Leaderboard, Game History, Settings, Pause, Game Over, and Victory screens |
| `Renderer3D`, `HudRenderer`, `AudioManager` | 3D world/ghost rendering with GLSL shaders, HUD/door labels, and procedural horror sound effects |

---

## 7. Data Structures & Algorithms Integration

| Data Structure / Algorithm | Source File | Purpose in *The Last Equation* |
| --- | --- | --- |
| **Singly Linked List (`QuestionHistory`)** | `src/ds/SinglyLinkedList.hpp` | Stores question & answer history during each run; displayed on Game Over / Victory |
| **Doubly Linked List (`DoublyLinkedList`)** | `src/ds/DoublyLinkedList.hpp` | Stores previous sessions (`history.txt`) with Previous/Next navigation in **Game History** |
| **Circular Linked List (`CircularLinkedList`)** | `src/ds/CircularLinkedList.hpp` | Loops math questions endlessly in **Practice Mode** without ghosts |
| **Stack (`Stack<int>`)** | `src/ds/Stack.hpp` | Tracks completed stages and displays them in reverse (LIFO) order |
| **Queue (`Queue<Question>`)** | `src/ds/Queue.hpp` | Manages upcoming 5-stage questions in FIFO order; advances only on correct door entry |
| **Bubble, Selection, Insertion Sort** | `src/ds/SortingAlgorithms.hpp` | Manually sorts **Leaderboard** entries by Stages+Time, Fastest Time, or Score |
| **Binary Search Tree (`BinarySearchTree`)** | `src/ds/BinarySearchTree.hpp` | Indexes `leaderboard.txt` by score (with duplicates), supporting Search, Min/Max, Inorder/Preorder/Postorder |

---

## 8. File I/O

- **`assets/questions.txt`:** Stores pipe-delimited questions (`stage|prompt|choice0|choice1|choice2|correct_index`) with validation and procedural fallback.
- **`savegame.txt`:** Stores `highest_stage`, `best_completed`, `total_escapes`, and `best_time_seconds`.
- **`history.txt`:** Stores session records to reconstruct the **Doubly Linked List** on startup.
- **`leaderboard.txt`:** Stores player scores to reconstruct the **Leaderboard** and **Binary Search Tree** on startup.

---

## 9. Development Plan

| Phase | Tasks |
| --- | --- |
| 1. Setup | Configure `g++`, raylib 6.0 (`lib/libraylib.a`), GLSL shaders, and Git repository |
| 2. Movement & Collision | Implement `Player` first-person camera, `WASD`/sprint, and AABB collision |
| 3. Linear Map & Doors | Build `Room` and `Door` classes with 3 physical doors (`A`, `B`, `C`) and swing animation |
| 4. Questions & File I/O | Implement `Question`, `QuestionManager`, `assets/questions.txt`, and `SaveManager` |
| 5. Haunted Room & Ghost | Implement `Ghost` encounter (door slam, appear, approach, attack, Game Over) |
| 6. 5-Stage Map | Build the 5 challenge rooms (Order of Operations to Final Equation) and Final Escape Room |
| 7. Data Structures | Implement SLL, DLL, CLL, Stack, Queue, Manual Sorting, and BST in `src/ds/` |
| 8. UI, Audio & Testing | Build all menus, `AudioManager`, `run_tests.bat` unit tests, and static `.exe` release |

---

## 10. Expected Result

A complete, playable 3D first-person mathematics horror escape game (**The Last Equation**) featuring 5 progressive challenge rooms, a suspenseful haunted-room ghost mechanic, full menus (Play Game, Practice Mode, Leaderboard, Game History, Controls, Settings, Exit), persistent save files, and automated unit tests demonstrating clean C++ OOP and all 7 Data Structures.
