@echo off
cd /d "%~dp0"
echo Compiling and running unit tests with g++ (no CMake)...
g++ -std=c++20 -O2 -Isrc ^
  tests/test_main.cpp ^
  src/core/Door.cpp ^
  src/core/Ghost.cpp ^
  src/core/LevelManager.cpp ^
  src/core/Player.cpp ^
  src/core/Question.cpp ^
  src/core/QuestionManager.cpp ^
  src/core/SaveData.cpp ^
  -o the_last_equation_tests.exe ^
  -static -static-libgcc -static-libstdc++

if %ERRORLEVEL% NEQ 0 (
    echo Test build failed!
    pause
    exit /b %ERRORLEVEL%
)
.\the_last_equation_tests.exe
