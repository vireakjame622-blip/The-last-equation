# PROJECT.md — Architecture & OOP Design

## Core Architecture (`tle` namespace)

- **`Entity`** (`src/core/Entity.hpp`): Abstract base class for 3D actors (`Player`, `Ghost`), demonstrating inheritance and polymorphism.
- **`Player`** (`src/core/Player.hpp/.cpp`): First-person movement (`WASD`), mouse look, sprint & stamina, flashlight (`F`), and smooth circle-vs-AABB wall/door collision.
- **`Ghost`** (`src/core/Ghost.hpp/.cpp`): Haunted-room entity (`Hidden -> Appearing -> Approaching -> Attacking -> Done`). Stays invisible until the player walks into an incorrect room.
- **`Door`** (`src/core/Door.hpp/.cpp`): Physical 3D door with `A/B/C` label, answer string, smooth swing/slam animation, collider, and entry trigger zone.
- **`Room`** (`src/core/Room.hpp`): Architectural room/corridor segment with wall AABBs, floor bounds, dark-room flag, and flickering wall lanterns.
- **`Question` & `QuestionManager`** (`src/core/Question.hpp/.cpp`, `src/core/QuestionManager.hpp/.cpp`): Polymorphic `QuestionSource` interface with `assets/questions.txt` loader, validation, choice shuffling, and 10-stage procedural fallback.
- **`LevelManager`** (`src/core/LevelManager.hpp/.cpp`): Builds the linear 10-stage haunted house, coordinates stage progression, haunted-room traps, and final escape.
- **`SaveManager`** (`src/core/SaveData.hpp/.cpp`): Reads/writes `savegame.txt`.
- **`Game`** (`src/app/Game.hpp/.cpp`): Main Menu (`Play`, `Controls`, `Settings`, `Exit`), Pause, Game Over, and Victory screens.
- **`Renderer3D`, `AssetManager`, `HudRenderer`, `AudioManager`**: 3D world/ghost rendering, preserved `horror.vs`/`horror.fs` shaders, procedural textures, 3D-projected door labels, and procedural horror audio.
