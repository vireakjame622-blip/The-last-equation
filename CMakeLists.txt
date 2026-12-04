cmake_minimum_required(VERSION 3.25)
project(EyesHorror3D VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(RAYLIB_SOURCE_DIR "C:/raylib/raylib" CACHE PATH "Path to local raylib source directory")
if(NOT EXISTS "${RAYLIB_SOURCE_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "raylib CMakeLists.txt not found at: ${RAYLIB_SOURCE_DIR}")
endif()

# Build raylib from local source with the active C/C++ toolchain to avoid MinGW runtime mismatches.
add_subdirectory("${RAYLIB_SOURCE_DIR}" "${CMAKE_BINARY_DIR}/raylib_build" EXCLUDE_FROM_ALL)

# Pure simulation, grid map, pathfinding, and AI library (headless-testable without OpenGL).
add_library(eyes_core STATIC
    src/core/WorldMap.cpp
    src/core/Pathfinder.cpp
    src/core/PlayerLogic.cpp
    src/core/KrasueAI.cpp
    src/core/MathQuiz.cpp
    src/core/QuestionManager.cpp
    src/core/SaveData.cpp
    src/core/GameSimulation.cpp
)
target_include_directories(eyes_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
if(MSVC)
    target_compile_options(eyes_core PRIVATE /W4)
else()
    target_compile_options(eyes_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Main 3D raylib game executable.
add_executable(eyes_horror
    src/main.cpp
    src/app/GameApp.cpp
    src/render/AssetManager.cpp
    src/render/Renderer3D.cpp
    src/render/HudRenderer.cpp
    src/audio/AudioSystem.cpp
)
target_link_libraries(eyes_horror PRIVATE eyes_core raylib)
if(MSVC)
    target_compile_options(eyes_horror PRIVATE /W4)
else()
    target_compile_options(eyes_horror PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Copy runtime assets next to the executable so launching from build/ works directly.
add_custom_command(TARGET eyes_horror POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:eyes_horror>/assets"
)

# Headless logic unit tests.
enable_testing()
add_executable(eyes_tests
    tests/test_main.cpp
)
target_link_libraries(eyes_tests PRIVATE eyes_core)
if(MSVC)
    target_compile_options(eyes_tests PRIVATE /W4)
else()
    target_compile_options(eyes_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME EyesCoreTests COMMAND eyes_tests)

