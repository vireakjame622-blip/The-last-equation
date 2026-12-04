#include "core/GameSimulation.hpp"
#include "core/MathQuiz.hpp"
#include "core/Pathfinder.hpp"
#include "core/QuestionManager.hpp"
#include "core/SaveData.hpp"
#include "core/WorldMap.hpp"

#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace eyes;

namespace {

void TestMapParsingAndCounts() {
    WorldMap map;
    // Verify loading the shipped floor plan relative to the repo root or build directory.
    bool loaded = map.LoadFromFile("assets/maps/mansion_floor1.txt");
    if (!loaded) {
        loaded = map.LoadFromFile("../assets/maps/mansion_floor1.txt");
    }
    assert(loaded && "Expected mansion_floor1.txt to load cleanly");
    assert(map.Width() == 25);
    assert(map.Height() == 21);

    int bags = 0;
    int eyes = 0;
    for (const auto& c : map.InitialCollectibles()) {
        if (c.kind == CollectibleSpawn::Kind::MoneyBag) ++bags;
        else ++eyes;
    }
    assert(bags == 12);
    assert(eyes == 4);
    assert(!map.Doors().empty());
    assert(!map.PatrolWaypoints().empty());
}

void TestWallAndDoorCollision() {
    const std::vector<std::string> lines = {
        "#####",
        "#P.D#",
        "#####"
    };
    WorldMap map;
    assert(map.LoadFromLines(lines));

    // Attempt to walk north into a solid wall.
    float px = map.PlayerSpawn().x;
    float pz = map.PlayerSpawn().z - 2.5f;
    map.ResolveCircleCollisions(px, pz, PlayerLogic::kCollisionRadius);
    const float minSafeZ = WorldMap::kTileSize + PlayerLogic::kCollisionRadius;
    assert(pz >= minSafeZ - 1e-3f);

    // Closed door blocks line of sight; open door restores it; closing blocked when player stands in tile.
    const Vec2f west = map.CellToWorldCenter(Vec2i{1, 1});
    const Vec2f doorCellCenter = map.CellToWorldCenter(Vec2i{3, 1});
    assert(!map.HasLineOfSight(west, doorCellCenter));

    bool nowOpen = false;
    assert(map.ToggleDoorAtCell(Vec2i{3, 1}, west, Vec2f{0.0f, 0.0f}, nowOpen));
    assert(nowOpen);
    for (int i = 0; i < 30; ++i) {
        map.UpdateDoors(0.05f);
    }
    assert(map.HasLineOfSight(west, doorCellCenter));

    // Refuse closing when player stands inside the doorway cell.
    assert(!map.ToggleDoorAtCell(Vec2i{3, 1}, doorCellCenter, Vec2f{0.0f, 0.0f}, nowOpen));
    // Allow closing once player steps away.
    assert(map.ToggleDoorAtCell(Vec2i{3, 1}, west, Vec2f{0.0f, 0.0f}, nowOpen));
    assert(!nowOpen);
}

void TestAStarPathfindingAroundWalls() {
    const std::vector<std::string> lines = {
        "#######",
        "#M.#..#",
        "#..#..#",
        "#....P#",
        "#######"
    };
    WorldMap map;
    assert(map.LoadFromLines(lines));

    const auto path = Pathfinder::FindGridPath(map, Vec2i{1, 1}, Vec2i{5, 3});
    assert(!path.empty());
    assert(path.back() == (Vec2i{5, 3}));
    for (const Vec2i& step : path) {
        assert(map.GetTile(step.x, step.z) != TileType::Wall);
    }
}

void TestKrasueAIStatesAndCatch() {
    const std::vector<std::string> lines = {
        "#########",
        "#P.....M#",
        "#########"
    };
    WorldMap map;
    assert(map.LoadFromLines(lines));

    KrasueAI ai;
    ai.Reset(map.MonsterSpawn());
    // Rotate Krasue toward west (-X) where the player stands in the corridor.
    // Initial yaw faces south; close distance or step forward triggers LoS chase when facing player.
    Vec2f closePlayer{map.MonsterSpawn().x - 1.5f, map.MonsterSpawn().z};
    const MonsterStepEvents ev = ai.Update(map, closePlayer, 0.016f);
    assert(ev.spottedPlayer);
    assert(ai.State() == MonsterState::Chase);
    assert(ai.IsRunWarningActive());

    // Simulate chasing until catch radius.
    for (int i = 0; i < 60; ++i) {
        ai.Update(map, closePlayer, 0.05f);
        if (ai.IsPlayerCaught(map, closePlayer)) {
            break;
        }
    }
    assert(ai.IsPlayerCaught(map, closePlayer));
}

void TestGameProgressionLootEyeAndEscape() {
    const std::vector<std::string> lines = {
        "#####",
        "#PBE#",
        "#..M#",
        "#####"
    };
    GameSimulation sim;
    assert(sim.StartFromLines(lines));
    assert(sim.TotalBags() == 1);
    assert(!sim.IsExitUnlocked());

    // Look east toward the Money Bag and Eye Rune.
    PlayerInput lookEast{};
    lookEast.lookDeltaX = 1.5708f; // +90 deg -> facing +X
    sim.Step(lookEast, false, false, 0.016f);

    // Move closer to the Money Bag at (2, 1) and collect it.
    PlayerInput moveEast{};
    moveEast.moveForward = 1.0f;
    for (int i = 0; i < 12; ++i) {
        sim.Step(moveEast, false, false, 0.05f);
    }
    const SimulationEvents bagEv = sim.Step(PlayerInput{}, true, false, 0.016f);
    assert(bagEv.collectedBag);
    assert(sim.BagsCollected() == 1);
    assert(sim.IsExitUnlocked());

    // Collect Eye Rune at (3, 1) and activate Eye Vision.
    for (int i = 0; i < 15; ++i) {
        sim.Step(moveEast, false, false, 0.05f);
    }
    const SimulationEvents eyePickupEv = sim.Step(PlayerInput{}, true, false, 0.016f);
    assert(eyePickupEv.collectedEye);
    assert(sim.EyeCharges() == 1);

    const SimulationEvents eyeUseEv = sim.Step(PlayerInput{}, false, true, 0.016f);
    assert(eyeUseEv.activatedEye);
    assert(sim.IsEyeVisionActive());
    assert(sim.EyeCharges() == 0);

    // Cancel Eye Vision early, walk back to Exit cell P (1,1), look south toward Exit door, and escape.
    sim.Step(PlayerInput{}, false, true, 0.016f);
    assert(!sim.IsEyeVisionActive());

    PlayerInput moveBack{};
    moveBack.moveForward = -1.0f;
    for (int i = 0; i < 28; ++i) {
        sim.Step(moveBack, false, false, 0.05f);
    }
    PlayerInput lookSouth{};
    lookSouth.lookDeltaX = 1.5708f; // from +X (90 deg) -> +Z (180 deg, south)
    sim.Step(lookSouth, false, false, 0.016f);

    const SimulationEvents escapeEv = sim.Step(PlayerInput{}, true, false, 0.016f);
    assert(escapeEv.escaped);
    assert(sim.Outcome() == GameOutcome::Escaped);
}

void TestMathQuizAllTenStagesAndRandomization() {
    MathQuiz quiz;
    quiz.Seed(42u);

    std::array<int, 3> indexHits{0, 0, 0};
    for (int stage = 1; stage <= MathQuiz::kTotalStages; ++stage) {
        for (int sample = 0; sample < 6; ++sample) {
            const MathQuestion q = quiz.GenerateForStage(stage);
            assert(q.stage == stage);
            assert(!q.prompt.empty());
            assert(q.correctIndex >= 0 && q.correctIndex < 3);

            // Ensure all 3 door choices are distinct and exactly one matches correctAnswer.
            assert(q.choices[0] != q.choices[1]);
            assert(q.choices[0] != q.choices[2]);
            assert(q.choices[1] != q.choices[2]);

            int matchCount = 0;
            for (int i = 0; i < 3; ++i) {
                if (q.choices[static_cast<std::size_t>(i)] == q.correctAnswer) {
                    ++matchCount;
                    assert(i == q.correctIndex);
                }
            }
            assert(matchCount == 1);
            ++indexHits[static_cast<std::size_t>(q.correctIndex)];
        }
    }

    // Verify correct answer position is randomized across all 3 slots.
    assert(indexHits[0] > 0 && indexHits[1] > 0 && indexHits[2] > 0);
}

void TestTenStageMathDoorProgressionAndConsequence() {
    // 3-door room so all 3 Stage Doors are immediately reachable for deterministic testing.
    const std::vector<std::string> lines = {
        "#######",
        "#D.P.D#",
        "#..D..#",
        "#.....#",
        "#....M#",
        "#######"
    };

    GameSimulation sim;
    sim.SetQuizSeed(12345u);
    assert(sim.StartFromLines(lines));
    assert(sim.HasMathStages());
    assert(sim.TotalStages() == 10);
    assert(sim.CurrentStage() == 1);
    assert(sim.StagesCompleted() == 0);
    assert(!sim.IsExitUnlocked());

    auto aimAndWalkToCell = [&](Vec2i targetCell) {
        const Vec2f targetPos = sim.Map().CellToWorldCenter(targetCell);
        const Vec2f pPos = sim.Player().Position2D();
        const float dx = targetPos.x - pPos.x;
        const float dz = targetPos.z - pPos.z;
        const float targetYaw = std::atan2(dx, -dz);

        PlayerInput turn{};
        turn.lookDeltaX = NormalizeAngle(targetYaw - sim.Player().Yaw());
        sim.Step(turn, false, false, 0.016f);

        // Move close enough to interact without entering the door tile itself.
        for (int i = 0; i < 80; ++i) {
            if (Distance2D(sim.Player().Position2D(), targetPos) <= 2.1f) {
                break;
            }
            PlayerInput walk{};
            walk.moveForward = 1.0f;
            sim.Step(walk, false, false, 0.05f);
        }
    };

    // First, test picking a WRONG door on Stage 1: triggers immediate Ghost Jumpscare / Game Over.
    const int wrongIdx = (sim.CurrentQuestion().correctIndex + 1) % 3;
    const Vec2i wrongCell = sim.StageDoors()[static_cast<std::size_t>(wrongIdx)].cell;
    aimAndWalkToCell(wrongCell);
    const SimulationEvents wrongEv = sim.Step(PlayerInput{}, true, false, 0.016f);
    assert(wrongEv.mathWrong);
    assert(wrongEv.caught);
    assert(sim.Outcome() == GameOutcome::Caught);
    assert(sim.WasWrongDoorDeath());
    assert(sim.WrongAttempts() == 1);
    assert(sim.StagesCompleted() == 0);

    // Repeated interaction after Game Over must not progress stages.
    const SimulationEvents repeatEv = sim.Step(PlayerInput{}, true, false, 0.016f);
    assert(!repeatEv.mathCorrect);
    assert(sim.StagesCompleted() == 0);

    // Start a fresh 3-door room where Krasue is separated by a wall so we can deterministically clear all 10 stages.
    const std::vector<std::string> stageLines = {
        "#######",
        "#D.P.D#",
        "#..D..#",
        "#######",
        "#....M#",
        "#######"
    };
    sim.SetQuizSeed(12345u);
    assert(sim.StartFromLines(stageLines));

    // Clear all 10 stages by selecting the correct door each stage.
    for (int stage = 1; stage <= 10; ++stage) {
        assert(sim.CurrentStage() == stage);
        const int correctIdx = sim.CurrentQuestion().correctIndex;
        const Vec2i correctCell = sim.StageDoors()[static_cast<std::size_t>(correctIdx)].cell;
        aimAndWalkToCell(correctCell);
        const SimulationEvents okEv = sim.Step(PlayerInput{}, true, false, 0.016f);
        assert(okEv.mathCorrect);
        assert(sim.StagesCompleted() == stage);
    }

    assert(sim.IsExitUnlocked());

    // Verify Reset() restores Stage 1 and Playing state cleanly.
    sim.Reset();
    assert(sim.Outcome() == GameOutcome::Playing);
    assert(sim.CurrentStage() == 1);
    assert(sim.StagesCompleted() == 0);
    assert(!sim.IsExitUnlocked());
    assert(!sim.WasWrongDoorDeath());
}

void TestQuestionManagerFileLoadingAndSaveData() {
    QuestionManager qm;
    qm.Seed(777u);
    bool loaded = qm.LoadFromFile("assets/questions.txt");
    if (!loaded) {
        loaded = qm.LoadFromFile("../assets/questions.txt");
    }
    assert(loaded && "Expected assets/questions.txt to load cleanly");
    assert(qm.LoadedCount() >= 30);
    assert(qm.InvalidLineCount() == 0);

    for (int stage = 1; stage <= MathQuiz::kTotalStages; ++stage) {
        assert(qm.HasLoadedQuestionsForStage(stage));
        const MathQuestion q = qm.GetQuestionForStage(stage);
        assert(q.stage == stage);
        assert(q.choices[0] != q.choices[1]);
        assert(q.choices[0] != q.choices[2]);
        assert(q.choices[1] != q.choices[2]);
        assert(q.choices[static_cast<std::size_t>(q.correctIndex)] == q.correctAnswer);
    }

    // Missing file falls back gracefully to procedural questions.
    QuestionManager missingQm;
    missingQm.Seed(99u);
    assert(!missingQm.LoadFromFile("nonexistent_questions_file.txt"));
    const MathQuestion fallbackQ = missingQm.GetQuestionForStage(8);
    assert(fallbackQ.stage == 8);
    assert(!fallbackQ.prompt.empty());

    // SaveManager round-trip test.
    const std::string tempSave = "test_savegame_tmp.txt";
    SaveRecord rec{};
    SaveManager::RecordRun(rec, 6, 5, false, 42.5f);
    assert(rec.highestStageReached == 6);
    assert(rec.bestCompletedChallenges == 5);
    assert(rec.totalEscapes == 0);

    SaveManager::RecordRun(rec, 10, 10, true, 95.0f);
    assert(SaveManager::Save(tempSave, rec));

    const SaveRecord loadedRec = SaveManager::Load(tempSave);
    assert(loadedRec.highestStageReached == 10);
    assert(loadedRec.bestCompletedChallenges == 10);
    assert(loadedRec.totalEscapes == 1);
    assert(std::abs(loadedRec.bestTimeSeconds - 95.0f) < 0.01f);
    std::remove(tempSave.c_str());
}

} // namespace

int main() {
    TestMapParsingAndCounts();
    TestWallAndDoorCollision();
    TestAStarPathfindingAroundWalls();
    TestKrasueAIStatesAndCatch();
    TestGameProgressionLootEyeAndEscape();
    TestMathQuizAllTenStagesAndRandomization();
    TestTenStageMathDoorProgressionAndConsequence();
    TestQuestionManagerFileLoadingAndSaveData();
    std::cout << "All EyesCoreTests passed!" << std::endl;
    return 0;
}

