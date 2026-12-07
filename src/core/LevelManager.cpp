#include "core/LevelManager.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace tle {

bool LevelManager::LoadQuestionsFromFile(const std::string& questionsPath) {
    return questionManager_.LoadFromFile(questionsPath);
}

void LevelManager::SetSeed(std::uint32_t seed) noexcept {
    questionManager_.Seed(seed);
}

void LevelManager::StartNewGame() {
    currentStage_ = 1;
    stagesCompleted_ = 0;
    activeTrapDoorIndex_ = -1;
    elapsedTime_ = 0.0f;
    outcome_ = GameOutcome::Playing;

    ghost_.Reset();
    player_.Reset(Vec2f{0.0f, 5.2f}, 0.0f);

    stageQuestions_.clear();
    stageQuestions_.reserve(kTotalStages);
    upcomingQuestions_.Clear();
    completedStagesStack_.Clear();
    questionHistory_.Clear();

    for (int s = 1; s <= kTotalStages; ++s) {
        // Use the harder math topics (old stages 6..10: Order of Ops, Negatives, Fractions, Algebra, Final Eq)
        Question q = questionManager_.GetQuestionForStage(s + 5);
        q.stage = s;
        stageQuestions_.push_back(q);
        upcomingQuestions_.Enqueue(q);
    }

    stageDoorOpenedOnce_.assign(kTotalStages, false);
    stageCleared_.assign(kTotalStages, false);

    BuildLinearMansion();
}

void LevelManager::BuildLinearMansion() {
    rooms_.clear();
    doors_.clear();
    staticColliders_.clear();

    // 1. Starting Room + Entry Corridor leading north (-Z) to Stage 1.
    Room startRoom(RoomKind::Start, AABB2D{-3.5f, 3.5f, 1.5f, 7.5f});
    startRoom.AddWall(-3.9f, 3.9f, 7.5f, 7.9f);   // South wall
    startRoom.AddWall(-3.9f, -3.5f, 1.5f, 7.9f);  // West wall
    startRoom.AddWall(3.5f, 3.9f, 1.5f, 7.9f);    // East wall
    startRoom.AddWall(-3.9f, -1.8f, 1.1f, 1.5f);  // North-West wall
    startRoom.AddWall(1.8f, 3.9f, 1.1f, 1.5f);    // North-East wall
    startRoom.AddLantern(Vec3f{-3.2f, 2.2f, 4.5f});
    startRoom.AddLantern(Vec3f{3.2f, 2.2f, 4.5f});
    rooms_.push_back(startRoom);

    Room entryCorridor(RoomKind::SafeCorridor, AABB2D{-1.8f, 1.8f, -3.0f, 1.5f});
    entryCorridor.AddWall(-2.2f, -1.8f, -3.0f, 1.5f);
    entryCorridor.AddWall(1.8f, 2.2f, -3.0f, 1.5f);
    entryCorridor.AddLantern(Vec3f{-1.55f, 2.2f, -0.8f});
    rooms_.push_back(entryCorridor);

    constexpr float kLaneX[3] = {-3.4f, 0.0f, 3.4f};

    // 2. Ten Linear Challenge Stages (Stages 1..10).
    for (int s = 0; s < kTotalStages; ++s) {
        const float zBase = -static_cast<float>(s) * 22.0f;
        const Question& q = stageQuestions_[static_cast<std::size_t>(s)];

        // Challenge Room
        Room challenge(RoomKind::Challenge, AABB2D{-5.5f, 5.5f, zBase - 9.0f, zBase - 3.0f});
        challenge.AddWall(-5.9f, -1.8f, zBase - 3.0f, zBase - 2.6f); // South-West
        challenge.AddWall(1.8f, 5.9f, zBase - 3.0f, zBase - 2.6f);   // South-East
        challenge.AddWall(-5.9f, -5.5f, zBase - 9.2f, zBase - 2.6f); // West
        challenge.AddWall(5.5f, 5.9f, zBase - 9.2f, zBase - 2.6f);   // East

        // North wall with 3 doorways at X = -3.4, 0.0, +3.4 (each 1.6m wide)
        challenge.AddWall(-5.5f, -4.2f, zBase - 9.2f, zBase - 8.8f);
        challenge.AddWall(-2.6f, -0.8f, zBase - 9.2f, zBase - 8.8f);
        challenge.AddWall(0.8f, 2.6f, zBase - 9.2f, zBase - 8.8f);
        challenge.AddWall(4.2f, 5.5f, zBase - 9.2f, zBase - 8.8f);

        challenge.AddLantern(Vec3f{-5.2f, 2.2f, zBase - 6.0f});
        challenge.AddLantern(Vec3f{5.2f, 2.2f, zBase - 6.0f});
        for (int k = 0; k < 3; ++k) {
            challenge.AddLantern(Vec3f{kLaneX[k], 2.82f, zBase - 8.7f});
            doors_.emplace_back(
                s, k,
                Vec3f{kLaneX[k], 0.0f, zBase - 9.0f},
                q.choices[static_cast<std::size_t>(k)],
                k == q.correctIndex
            );
        }
        rooms_.push_back(std::move(challenge));

        // Behind each of the 3 doors: 1 Safe Corridor, 2 Haunted Dark Rooms.
        for (int k = 0; k < 3; ++k) {
            const float lx = kLaneX[k];
            const bool isCorrect = (k == q.correctIndex);

            if (!isCorrect) {
                Room haunted(RoomKind::Haunted, AABB2D{lx - 1.4f, lx + 1.4f, zBase - 15.0f, zBase - 9.0f}, true);
                haunted.AddWall(lx - 1.6f, lx - 1.4f, zBase - 15.2f, zBase - 9.0f);
                haunted.AddWall(lx + 1.4f, lx + 1.6f, zBase - 15.2f, zBase - 9.0f);
                haunted.AddWall(lx - 1.6f, lx + 1.6f, zBase - 15.4f, zBase - 15.0f);
                rooms_.push_back(std::move(haunted));
            } else {
                Room safeLane(RoomKind::SafeCorridor, AABB2D{lx - 1.4f, lx + 1.4f, zBase - 16.0f, zBase - 9.0f});
                safeLane.AddWall(lx - 1.6f, lx - 1.4f, zBase - 16.0f, zBase - 9.0f);
                safeLane.AddWall(lx + 1.4f, lx + 1.6f, zBase - 16.0f, zBase - 9.0f);
                safeLane.AddLantern(Vec3f{lx - 1.15f, 2.2f, zBase - 12.5f});
                rooms_.push_back(std::move(safeLane));

                // Connecting vestibule funneling back to X = 0
                Room vest(RoomKind::SafeCorridor, AABB2D{-4.8f, 4.8f, zBase - 19.0f, zBase - 16.0f});
                if (lx - 1.4f > -4.8f) {
                    vest.AddWall(-5.2f, lx - 1.4f, zBase - 16.2f, zBase - 15.8f);
                }
                if (lx + 1.4f < 4.8f) {
                    vest.AddWall(lx + 1.4f, 5.2f, zBase - 16.2f, zBase - 15.8f);
                }
                vest.AddWall(-5.2f, -4.8f, zBase - 19.2f, zBase - 15.8f);
                vest.AddWall(4.8f, 5.2f, zBase - 19.2f, zBase - 15.8f);
                vest.AddWall(-5.2f, -1.8f, zBase - 19.2f, zBase - 18.8f);
                vest.AddWall(1.8f, 5.2f, zBase - 19.2f, zBase - 18.8f);
                vest.AddLantern(Vec3f{0.0f, 2.2f, zBase - 18.6f});
                rooms_.push_back(std::move(vest));

                // Center corridor to next Challenge Room (or Escape Room)
                Room nextCorridor(RoomKind::SafeCorridor, AABB2D{-1.8f, 1.8f, zBase - 25.0f, zBase - 19.0f});
                nextCorridor.AddWall(-2.2f, -1.8f, zBase - 25.0f, zBase - 19.0f);
                nextCorridor.AddWall(1.8f, 2.2f, zBase - 25.0f, zBase - 19.0f);
                nextCorridor.AddLantern(Vec3f{1.55f, 2.2f, zBase - 22.0f});
                rooms_.push_back(std::move(nextCorridor));
            }
        }
    }

    // 3. Final Escape Room after Stage 10.
    const float zEsc = -static_cast<float>(kTotalStages) * 22.0f;
    Room escapeRoom(RoomKind::Escape, AABB2D{-4.0f, 4.0f, zEsc - 9.0f, zEsc - 3.0f});
    escapeRoom.AddWall(-4.4f, -1.8f, zEsc - 3.0f, zEsc - 2.6f);
    escapeRoom.AddWall(1.8f, 4.4f, zEsc - 3.0f, zEsc - 2.6f);
    escapeRoom.AddWall(-4.4f, -4.0f, zEsc - 9.2f, zEsc - 2.6f);
    escapeRoom.AddWall(4.0f, 4.4f, zEsc - 9.2f, zEsc - 2.6f);
    escapeRoom.AddWall(-4.4f, 4.4f, zEsc - 9.4f, zEsc - 9.0f);
    escapeRoom.AddLantern(Vec3f{-3.6f, 2.3f, zEsc - 6.0f});
    escapeRoom.AddLantern(Vec3f{3.6f, 2.3f, zEsc - 6.0f});
    escapeRoom.AddLantern(Vec3f{0.0f, 2.8f, zEsc - 8.6f});
    rooms_.push_back(std::move(escapeRoom));

    escapeGatePos_ = Vec3f{0.0f, 0.0f, zEsc - 8.6f};

    for (const Room& r : rooms_) {
        for (const AABB2D& w : r.Walls()) {
            staticColliders_.push_back(w);
        }
    }
}

std::vector<AABB2D> LevelManager::GatherActiveColliders() const {
    std::vector<AABB2D> all = staticColliders_;
    for (const Door& d : doors_) {
        if (d.IsBlockingMovement()) {
            all.push_back(d.ClosedCollider());
        }
    }
    return all;
}

const Question& LevelManager::CurrentQuestion() const noexcept {
    if (!upcomingQuestions_.IsEmpty()) {
        return upcomingQuestions_.Front();
    }
    const int idx = std::clamp(currentStage_ - 1, 0, kTotalStages - 1);
    return stageQuestions_[static_cast<std::size_t>(idx)];
}

int LevelManager::CalculateScore() const noexcept {
    int score = stagesCompleted_ * 100;
    if (IsExitUnlocked()) {
        score += std::max(0, 500 - static_cast<int>(elapsedTime_));
    }
    return score;
}

int LevelManager::FindTargetedDoor() const noexcept {
    if (outcome_ != GameOutcome::Playing) {
        return -1;
    }
    const Vec3f eye = player_.EyePosition();
    const Vec3f dir = player_.LookDirection();

    int bestIdx = -1;
    float bestScore = std::numeric_limits<float>::max();

    for (std::size_t i = 0; i < doors_.size(); ++i) {
        const Door& d = doors_[i];
        if (d.IsOpen() || d.IsLocked()) {
            continue;
        }
        const Vec3f dc = d.Center();
        const float dx = dc.x - eye.x;
        const float dy = 1.35f - eye.y;
        const float dz = dc.z - eye.z;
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
            bestIdx = static_cast<int>(i);
        }
    }
    return bestIdx;
}

std::string LevelManager::CurrentInteractPrompt() const {
    const int doorIdx = FindTargetedDoor();
    if (doorIdx >= 0) {
        const Door& d = doors_[static_cast<std::size_t>(doorIdx)];
        return std::string("[E] Open Door ") + d.Label() + " (" + d.AnswerText() + ")";
    }
    return "";
}

StepEvents LevelManager::Step(const PlayerInput& input, bool interactPressed, float dt) {
    StepEvents events{};

    if (outcome_ == GameOutcome::Caught || outcome_ == GameOutcome::Escaped) {
        return events;
    }

    elapsedTime_ += dt;

    for (Door& d : doors_) {
        d.Update(dt);
    }

    // Haunted room trap sequence: player is locked inside while the ghost approaches and attacks.
    if (outcome_ == GameOutcome::TrappedInHauntedRoom) {
        player_.UpdateWithInput(input, GatherActiveColliders(), dt, true);
        bool startedAttack = false;
        bool finished = false;
        ghost_.UpdateEncounter(player_.Position(), dt, startedAttack, finished);
        if (startedAttack) {
            events.ghostAttackStarted = true;
        }
        if (finished) {
            outcome_ = GameOutcome::Caught;
            events.caught = true;
        }
        return events;
    }

    // Normal exploration & puzzle solving.
    const auto colliders = GatherActiveColliders();
    player_.UpdateWithInput(input, colliders, dt, false);
    events.footstep = player_.ConsumeFootstepTrigger();

    if (interactPressed) {
        const int targetIdx = FindTargetedDoor();
        if (targetIdx >= 0) {
            Door& chosen = doors_[static_cast<std::size_t>(targetIdx)];
            chosen.Open();
            events.doorOpened = true;

            // Lock the other 2 doors in this stage once a door is opened.
            for (Door& other : doors_) {
                if (other.StageIndex() == chosen.StageIndex() && other.OptionIndex() != chosen.OptionIndex()) {
                    other.SetLocked(true);
                }
            }
        }
    }

    // Check if the player has physically walked through an opened door.
    const Vec3f pPos = player_.Position();
    for (std::size_t i = 0; i < doors_.size(); ++i) {
        Door& d = doors_[i];
        if (!d.IsOpen()) {
            continue;
        }
        if (d.EntryTriggerZone().Contains(pPos.x, pPos.z)) {
            if (!d.IsCorrect()) {
                // Record wrong answer in Singly Linked List history.
                const Question& q = stageQuestions_[static_cast<std::size_t>(d.StageIndex())];
                questionHistory_.InsertAtEnd(ds::QuestionHistoryRecord{
                    d.StageIndex() + 1,
                    q.prompt,
                    d.AnswerText(),
                    q.correctAnswer,
                    false
                });

                // Incorrect door: slam door shut behind player and spawn ghost inside the dark room!
                d.Close(true);
                d.SetLocked(true);
                activeTrapDoorIndex_ = static_cast<int>(i);
                outcome_ = GameOutcome::TrappedInHauntedRoom;

                const Vec3f ghostSpawn{d.Center().x, 0.0f, d.Center().z - 5.1f};
                ghost_.ActivateInRoom(ghostSpawn, pPos);
                events.doorSlammed = true;
                events.ghostAppeared = true;
                return events;
            } else {
                const std::size_t sIdx = static_cast<std::size_t>(d.StageIndex());
                if (!stageCleared_[sIdx]) {
                    stageCleared_[sIdx] = true;
                    const int clearedStage = d.StageIndex() + 1;
                    stagesCompleted_ = std::max(stagesCompleted_, clearedStage);

                    // Record correct answer in SLL, push stage onto Stack, and advance FIFO Queue.
                    const Question& q = stageQuestions_[sIdx];
                    questionHistory_.InsertAtEnd(ds::QuestionHistoryRecord{
                        clearedStage,
                        q.prompt,
                        d.AnswerText(),
                        q.correctAnswer,
                        true
                    });
                    completedStagesStack_.Push(clearedStage);
                    Question dequeued{};
                    upcomingQuestions_.Dequeue(dequeued);

                    if (currentStage_ < kTotalStages) {
                        currentStage_ = d.StageIndex() + 2;
                    }
                    events.enteredSafeCorridor = true;
                }
            }
        }
    }

    // Check if the player reached the Final Escape Gate after clearing Stage 10.
    if (IsExitUnlocked() && pPos.z <= escapeGatePos_.z + 1.8f && std::abs(pPos.x) <= 2.2f) {
        outcome_ = GameOutcome::Escaped;
        events.escaped = true;
    }

    return events;
}

} // namespace tle
