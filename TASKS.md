# TASKS.md — Rebuild Checklist

- [x] Create recoverable Git backup (`backup-eyes-edition` tag) and remove outdated gameplay files/executables.
- [x] Design and implement OOP core (`Entity`, `Player`, `Ghost`, `Door`, `Room`, `Question`, `QuestionManager`, `LevelManager`, `SaveManager`).
- [x] Build linear 10-stage haunted house (Starting Room, 10 Challenge Rooms, 3 doors each, 1 Safe Corridor + 2 Haunted Rooms per stage, Final Escape Room).
- [x] Implement delayed haunted-room ghost sequence (door opens -> player walks inside -> door slams -> ghost appears, approaches, attacks -> Game Over).
- [x] Implement `Game` UI (`Play`, `Controls`, `Settings`, `Exit`, `Pause`, `Game Over`, `Victory`).
- [x] Build `the_last_equation.exe` and `the_last_equation_tests.exe`, run CTest and `--smoke-test`.
- [x] Update all documentation (`README.md`, `PROJECT.md`, `TASKS.md`, `PROGRESS.md`, `REPORT.md`).
