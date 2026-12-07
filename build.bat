@echo off
cd /d "%~dp0"
echo Compiling The Last Equation with g++ (no CMake)...
g++ -std=c++20 -O2 -Isrc -IC:/raylib/raylib/src ^
  src/main.cpp ^
  src/app/Game.cpp ^
  src/audio/AudioManager.cpp ^
  src/core/Door.cpp ^
  src/core/Ghost.cpp ^
  src/core/LevelManager.cpp ^
  src/core/Player.cpp ^
  src/core/Question.cpp ^
  src/core/QuestionManager.cpp ^
  src/core/SaveData.cpp ^
  src/render/AssetManager.cpp ^
  src/render/HudRenderer.cpp ^
  src/render/Renderer3D.cpp ^
  lib/libraylib.a ^
  -o the_last_equation.exe ^
  -static -static-libgcc -static-libstdc++ ^
  -lopengl32 -lgdi32 -lwinmm

if %ERRORLEVEL% NEQ 0 (
    echo Build failed!
    pause
    exit /b %ERRORLEVEL%
)
echo Build succeeded: the_last_equation.exe
