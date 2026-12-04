#include "core/GameSimulation.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace eyes {

bool GameSimulation::StartFromFile(const std::string& mapPath) {
    if (!map_.LoadFromFile(mapPath)) {
        return false;
    }
    InitializeStateFromMap();
    return true;
}

bool GameSimulation::StartFromLines(const std::vector<std::string>& lines) {
    if (!map_.LoadFromLines(lines)) {
        return false;
    }
    InitializeStateFromMap();
    return true;
}

bool GameSimulation::LoadQuestionsFromFile(const std::string& questionsPath) {
    return questionManager_.LoadFromFile(questionsPath);
}

void GameSimulation::Reset() {
    InitializeStateFromMap();
}

void GameSimulation::SetQuizSeed(std::uint32_t seed) noexcept {
    questionManager_.Seed(seed);
}

void GameSimulation::InitializeStateFromMap() {
    collectibles_ = map_.InitialCollectibles();
    totalBags_ = 0;
    for (const auto& item : collectibles_) {
        if (item.kind == CollectibleSpawn::Kind::MoneyBag) {
            ++totalBags_;
        }
    }
    bagsCollected_ = 0;
    eyeCharges_ = 0;
    eyesUsed_ = 0;
    eyeVisionTimer_ = 0.0f;
    elapsedTime_ = 0.0f;
    outcome_ = GameOutcome::Playing;

    player_.Reset(map_.PlayerSpawn(), 0.0f);
    monster_.Reset(map_.MonsterSpawn());

    hasMathStages_ = (map_.Doors().size() >= 3);
    currentStage_ = 1;
    stagesCompleted_ = 0;
    wrongAttempts_ = 0;
    wrongAnswerFlash_ = 0.0f;
    stageClearedFlash_ = 0.0f;
    wrongDoorDeath_ = false;
    stageDoors_ = {};

    if (hasMathStages_) {
        exitUnlocked_ = false;
        SetupStage(1);
    } else {
        exitUnlocked_ = (totalBags_ == 0);
    }
}

int GameSimulation::FindStageDoorIndex(Vec2i cell) const noexcept {
    for (int i = 0; i < 3; ++i) {
        const auto& opt = stageDoors_[static_cast<std::size_t>(i)];
        if (opt.active && opt.cell == cell) {
            return i;
        }
    }
    return -1;
}

void GameSimulation::SetupStage(int stage) {
    if (!hasMathStages_) {
        return;
    }
    currentStage_ = std::clamp(stage, 1, MathQuiz::kTotalStages);
    currentQuestion_ = questionManager_.GetQuestionForStage(currentStage_);

    // Select the 3 nearest doors to the player so each stage presents 3 reachable doors.
    struct DoorDist {
        Vec2i cell{};
        float distSq = 0.0f;
    };
    const Vec2f pPos = player_.Position2D();
    const Vec2i pCell = map_.WorldToCell(pPos);
    std::vector<DoorDist> candidates;
    candidates.reserve(map_.Doors().size());
    for (const auto& door : map_.Doors()) {
        if (door.cell == pCell && map_.Doors().size() > 3) {
            continue;
        }
        const Vec2f dCenter = map_.CellToWorldCenter(door.cell);
        candidates.push_back(DoorDist{door.cell, DistanceSq2D(pPos, dCenter)});
    }
    std::sort(candidates.begin(), candidates.end(), [](const DoorDist& a, const DoorDist& b) {
        return a.distSq < b.distSq;
    });

    for (int i = 0; i < 3; ++i) {
        if (i < static_cast<int>(candidates.size())) {
            const Vec2i cell = candidates[static_cast<std::size_t>(i)].cell;
            map_.CloseDoorAtCell(cell, player_.Position2D(), monster_.Position2D());
            stageDoors_[static_cast<std::size_t>(i)] = StageDoorOption{
                cell,
                static_cast<char>('A' + i),
                currentQuestion_.choices[static_cast<std::size_t>(i)],
                true
            };
        } else {
            stageDoors_[static_cast<std::size_t>(i)] = StageDoorOption{};
        }
    }
}

InteractTarget GameSimulation::CurrentInteractTarget() const {
    const Vec3f eye = player_.EyePosition();
    const Vec3f dir = player_.LookDirection();

    InteractTarget best{};
    float bestScore = std::numeric_limits<float>::max();

    // Check collectibles within reach, preferring targets closest to the center crosshair.
    for (std::size_t i = 0; i < collectibles_.size(); ++i) {
        const auto& item = collectibles_[i];
        if (item.collected) {
            continue;
        }
        const float dx = item.position.x - eye.x;
        const float dy = item.position.y - eye.y;
        const float dz = item.position.z - eye.z;
        const float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
        if (dist > kInteractRange) {
            continue;
        }
        const float invDist = (dist > 1e-4f) ? (1.0f / dist) : 1.0f;
        const float align = (dx * dir.x + dy * dir.y + dz * dir.z) * invDist;
        if (align < 0.45f && dist > 1.25f) {
            continue;
        }
        const float score = dist - align * 1.5f;
        if (score < bestScore) {
            bestScore = score;
            best.index = static_cast<int>(i);
            best.cell = item.cell;
            if (item.kind == CollectibleSpawn::Kind::MoneyBag) {
                best.kind = InteractKind::MoneyBag;
                best.prompt = "[E] Pick up Money Bag";
            } else {
                best.kind = InteractKind::EyeRune;
                best.prompt = "[E] Collect Eye Rune";
            }
        }
    }

    // Check nearby doors in front of player.
    for (const auto& door : map_.Doors()) {
        const Vec2f doorCenter = map_.CellToWorldCenter(door.cell);
        const float dx = doorCenter.x - eye.x;
        const float dy = 1.4f - eye.y;
        const float dz = doorCenter.z - eye.z;
        const float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
        if (dist > kInteractRange) {
            continue;
        }
        const float invDist = (dist > 1e-4f) ? (1.0f / dist) : 1.0f;
        const float align = (dx * dir.x + dy * dir.y + dz * dir.z) * invDist;
        if (align < 0.55f) {
            continue;
        }
        const float score = dist - align * 1.4f;
        if (score < bestScore) {
            bestScore = score;
            const int stageDoorIdx = FindStageDoorIndex(door.cell);
            if (stageDoorIdx >= 0) {
                const auto& opt = stageDoors_[static_cast<std::size_t>(stageDoorIdx)];
                best.kind = InteractKind::MathDoor;
                best.index = stageDoorIdx;
                best.cell = door.cell;
                best.prompt = std::string("[E] Door ") + opt.label + ": " + opt.answer;
            } else {
                best.kind = InteractKind::Door;
                best.cell = door.cell;
                best.prompt = door.isOpen ? "[E] Close Door" : "[E] Open Door";
            }
        }
    }

    // Check exit door at the south boundary behind the entrance foyer.
    const Vec2i exitCell = map_.ExitCell();
    const Vec2f exitPos = map_.CellToWorldCenter(exitCell);
    const Vec3f exitDoorPos{exitPos.x, 1.4f, exitPos.z + WorldMap::kTileSize * 0.48f};
    const float edx = exitDoorPos.x - eye.x;
    const float edy = exitDoorPos.y - eye.y;
    const float edz = exitDoorPos.z - eye.z;
    const float exitDist = std::sqrt(edx * edx + edy * edy + edz * edz);
    if (exitDist <= kInteractRange + 0.35f) {
        const float invDist = (exitDist > 1e-4f) ? (1.0f / exitDist) : 1.0f;
        const float align = (edx * dir.x + edy * dir.y + edz * dir.z) * invDist;
        if (align >= 0.35f && best.kind == InteractKind::None) {
            best.kind = InteractKind::ExitDoor;
            best.cell = exitCell;
            if (exitUnlocked_) {
                best.prompt = "[E] ESCAPE MANSION!";
            } else if (hasMathStages_) {
                best.prompt = "EXIT LOCKED - Clear all 10 Math Stages";
            } else {
                best.prompt = "EXIT LOCKED - Collect all Money Bags";
            }
        }
    }

    return best;
}

SimulationEvents GameSimulation::Step(const PlayerInput& input, bool interactPressed, bool eyePressed, float dt) {
    SimulationEvents events{};
    if (outcome_ != GameOutcome::Playing) {
        return events;
    }

    elapsedTime_ += dt;
    if (wrongAnswerFlash_ > 0.0f) {
        wrongAnswerFlash_ = std::max(0.0f, wrongAnswerFlash_ - dt * 1.1f);
    }
    if (stageClearedFlash_ > 0.0f) {
        stageClearedFlash_ = std::max(0.0f, stageClearedFlash_ - dt * 1.4f);
    }

    if (eyePressed) {
        if (eyeVisionTimer_ > 0.0f) {
            eyeVisionTimer_ = 0.0f;
        } else if (eyeCharges_ > 0) {
            --eyeCharges_;
            ++eyesUsed_;
            eyeVisionTimer_ = kEyeVisionDuration;
            events.activatedEye = true;
        }
    }

    if (eyeVisionTimer_ > 0.0f) {
        eyeVisionTimer_ = std::max(0.0f, eyeVisionTimer_ - dt);
    }

    const bool movementLocked = IsEyeVisionActive();
    player_.Update(input, map_, dt, movementLocked);
    events.footstep = player_.ConsumeFootstepTrigger();

    if (player_.IsSprinting()) {
        monster_.NotifyNoise(player_.Position2D(), 7.5f);
    }

    if (interactPressed && !movementLocked) {
        const InteractTarget target = CurrentInteractTarget();
        if (target.kind == InteractKind::MoneyBag && target.index >= 0) {
            auto& item = collectibles_[static_cast<std::size_t>(target.index)];
            if (!item.collected) {
                item.collected = true;
                ++bagsCollected_;
                events.collectedBag = true;
                if (!hasMathStages_ && bagsCollected_ >= totalBags_ && !exitUnlocked_) {
                    exitUnlocked_ = true;
                    events.exitJustUnlocked = true;
                }
            }
        } else if (target.kind == InteractKind::EyeRune && target.index >= 0) {
            auto& item = collectibles_[static_cast<std::size_t>(target.index)];
            if (!item.collected) {
                item.collected = true;
                ++eyeCharges_;
                events.collectedEye = true;
            }
        } else if (target.kind == InteractKind::MathDoor && target.index >= 0 && target.index < 3) {
            if (target.index == currentQuestion_.correctIndex) {
                map_.OpenDoorAtCell(target.cell);
                events.doorToggled = true;
                events.mathCorrect = true;
                ++stagesCompleted_;
                stageClearedFlash_ = 1.0f;
                if (stagesCompleted_ >= MathQuiz::kTotalStages) {
                    exitUnlocked_ = true;
                    events.exitJustUnlocked = true;
                    for (auto& opt : stageDoors_) {
                        opt.active = false;
                    }
                } else {
                    SetupStage(stagesCompleted_ + 1);
                }
            } else {
                // Wrong door triggers the ghost jumpscare and transitions to Game Over.
                ++wrongAttempts_;
                wrongAnswerFlash_ = 1.0f;
                wrongDoorDeath_ = true;
                eyeVisionTimer_ = 0.0f;
                events.mathWrong = true;
                events.caught = true;
                outcome_ = GameOutcome::Caught;
                return events;
            }
        } else if (target.kind == InteractKind::Door) {
            bool nowOpen = false;
            if (map_.ToggleDoorAtCell(target.cell, player_.Position2D(), monster_.Position2D(), nowOpen)) {
                events.doorToggled = true;
                monster_.NotifyNoise(map_.CellToWorldCenter(target.cell), 9.0f);
            }
        } else if (target.kind == InteractKind::ExitDoor && exitUnlocked_) {
            outcome_ = GameOutcome::Escaped;
            events.escaped = true;
            return events;
        }
    }

    map_.UpdateDoors(dt);

    const MonsterStepEvents monsterEvents = monster_.Update(map_, player_.Position2D(), dt);
    events.monsterSpottedPlayer = monsterEvents.spottedPlayer;
    events.monsterOpenedDoor = monsterEvents.openedDoor;

    if (monster_.IsPlayerCaught(map_, player_.Position2D())) {
        eyeVisionTimer_ = 0.0f;
        outcome_ = GameOutcome::Caught;
        events.caught = true;
    }

    return events;
}

} // namespace eyes

