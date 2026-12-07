#pragma once

#include "core/Door.hpp"
#include "core/Ghost.hpp"
#include "core/MathTypes.hpp"
#include "core/Player.hpp"
#include "core/Question.hpp"
#include "core/QuestionManager.hpp"
#include "core/Room.hpp"
#include "ds/Queue.hpp"
#include "ds/SinglyLinkedList.hpp"
#include "ds/Stack.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace tle {

enum class GameOutcome {
    Playing = 0,
    TrappedInHauntedRoom,
    Caught,
    Escaped
};

struct StepEvents {
    bool footstep = false;
    bool doorOpened = false;
    bool doorSlammed = false;
    bool enteredSafeCorridor = false;
    bool ghostAppeared = false;
    bool ghostAttackStarted = false;
    bool caught = false;
    bool escaped = false;
};

/// Owns the linear 10-stage haunted house, doors, rooms, player, and haunted-room ghost sequence.
class LevelManager {
public:
    static constexpr int kTotalStages = 5;
    static constexpr float kInteractRange = 2.6f;

    bool LoadQuestionsFromFile(const std::string& questionsPath);
    void SetSeed(std::uint32_t seed) noexcept;
    void StartNewGame();

    StepEvents Step(const PlayerInput& input, bool interactPressed, float dt);

    const Player& GetPlayer() const noexcept { return player_; }
    const Ghost& GetGhost() const noexcept { return ghost_; }
    const std::vector<Room>& Rooms() const noexcept { return rooms_; }
    const std::vector<Door>& Doors() const noexcept { return doors_; }
    const std::vector<Question>& StageQuestions() const noexcept { return stageQuestions_; }

    const Question& CurrentQuestion() const noexcept;
    int CurrentStage() const noexcept { return currentStage_; }         // 1..10
    int StagesCompleted() const noexcept { return stagesCompleted_; }   // 0..10
    int LoadedQuestionCount() const noexcept { return questionManager_.LoadedCount(); }
    float ElapsedTime() const noexcept { return elapsedTime_; }
    GameOutcome Outcome() const noexcept { return outcome_; }
    bool IsExitUnlocked() const noexcept { return stagesCompleted_ >= kTotalStages; }
    Vec3f EscapeGatePosition() const noexcept { return escapeGatePos_; }
    int CalculateScore() const noexcept;

    const ds::QuestionHistory& GetQuestionHistory() const noexcept { return questionHistory_; }
    const ds::Stack<int>& CompletedStagesStack() const noexcept { return completedStagesStack_; }
    const ds::Queue<Question>& UpcomingQuestionsQueue() const noexcept { return upcomingQuestions_; }

    /// Returns index into Doors() if player is aiming at an interactable door within reach, else -1.
    int FindTargetedDoor() const noexcept;
    std::string CurrentInteractPrompt() const;

private:
    QuestionManager questionManager_;
    Player player_;
    Ghost ghost_;
    std::vector<Room> rooms_;
    std::vector<Door> doors_;
    std::vector<AABB2D> staticColliders_;
    std::vector<Question> stageQuestions_;
    ds::Queue<Question> upcomingQuestions_;
    ds::Stack<int> completedStagesStack_;
    ds::QuestionHistory questionHistory_;

    int currentStage_ = 1;
    int stagesCompleted_ = 0;
    int activeTrapDoorIndex_ = -1;
    float elapsedTime_ = 0.0f;
    GameOutcome outcome_ = GameOutcome::Playing;
    Vec3f escapeGatePos_{0.0f, 0.0f, -228.5f};

    std::vector<bool> stageDoorOpenedOnce_;
    std::vector<bool> stageCleared_;

    void BuildLinearMansion();
    std::vector<AABB2D> GatherActiveColliders() const;
};

} // namespace tle
