# PROGRESS.md — Full Rebuild Summary

## Deleted Outdated Files
- Removed previous `EYES` gameplay files: `KrasueAI.*`, `Pathfinder.*`, `WorldMap.*`, `PlayerLogic.*`, `GameSimulation.*`, `MathQuiz.*`, `GameApp.*`, `AudioSystem.*`, `assets/maps/mansion_floor1.txt`, and obsolete `build/eyes_horror.exe` / `build/eyes_tests.exe`.

## Preserved Assets & Infrastructure
- Preserved `assets/shaders/horror.vs` & `assets/shaders/horror.fs`, `assets/questions.txt`, procedural texture/audio synthesis, Git history (with tag `backup-eyes-edition`), and raylib 6.0 CMake setup.

## New Game Implementation
- Built **The Last Equation** (`the_last_equation.exe`) from scratch around the linear 10-stage haunted house, physical `A/B/C` doors, safe corridors, and dark haunted rooms where the ghost only appears after the player enters an incorrect room.
