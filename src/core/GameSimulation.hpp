#pragma once

#include "core/KrasueAI.hpp"
#include "core/MathQuiz.hpp"
#include "core/MathTypes.hpp"
#include "core/PlayerLogic.hpp"
#include "core/QuestionManager.hpp"
#include "core/WorldMap.hpp"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace eyes {

enum class GameOutcome {
    Playing = 0,
    Caught,
    Escaped
};

enum class InteractKind {
    None = 0,
    MoneyBag,
    EyeRune,
    Door,
    MathDoor,
    ExitDoor
};

struct StageDoorOption {
    Vec2i cell{};
    char label = 'A';   // 'A', 'B', or 'C'
    std::string answer; // e.g. "54" or "3/4"
    bool active = false;
};

struct InteractTarget {
    InteractKind kind = InteractKind::None;
    int index = -1;
    Vec2i cell{};
    std::string prompt;
};

struct SimulationEvents {
    bool footstep = false;
    bool collectedBag = false;
    bool collectedEye = false;
    bool activatedEye = false;
    bool doorToggled = false;
    bool mathCorrect = false;
    bool mathWrong = false;
    bool monsterOpenedDoor = false;
    bool monsterSpottedPlayer = false;
    bool exitJustUnlocked = false;
    bool caught = false;
    bool escaped = false;
};

/// Coordinates map, player, Krasue AI, collectibles, 10-stage math doors, Eye-Vision, and win/loss state.
class GameSimulation {
public:
    static constexpr float kEyeVisionDuration = 4.0f;
    static constexpr float kInteractRange = 2.65f;

    bool StartFromFile(const std::string& mapPath);
    bool StartFromLines(const std::vector<std::string>& lines);
    bool LoadQuestionsFromFile(const std::string& questionsPath);
    void Reset();
    void SetQuizSeed(std::uint32_t seed) noexcept;

    SimulationEvents Step(const PlayerInput& input, bool interactPressed, bool eyePressed, float dt);

    const WorldMap& Map() const noexcept { return map_; }
    const PlayerLogic& Player() const noexcept { return player_; }
    const KrasueAI& Monster() const noexcept { return monster_; }
    const std::vector<CollectibleSpawn>& Collectibles() const noexcept { return collectibles_; }

    InteractTarget CurrentInteractTarget() const;

    int BagsCollected() const noexcept { return bagsCollected_; }
    int TotalBags() const noexcept { return totalBags_; }
    int EyeCharges() const noexcept { return eyeCharges_; }
    int EyesUsed() const noexcept { return eyesUsed_; }
    bool IsEyeVisionActive() const noexcept { return eyeVisionTimer_ > 0.0f; }
    float EyeVisionRemaining() const noexcept { return eyeVisionTimer_; }
    bool IsExitUnlocked() const noexcept { return exitUnlocked_; }
    float ElapsedTime() const noexcept { return elapsedTime_; }
    GameOutcome Outcome() const noexcept { return outcome_; }

    bool HasMathStages() const noexcept { return hasMathStages_; }
    int CurrentStage() const noexcept { return currentStage_; }
    int StagesCompleted() const noexcept { return stagesCompleted_; }
    int TotalStages() const noexcept { return MathQuiz::kTotalStages; }
    int WrongAttempts() const noexcept { return wrongAttempts_; }
    const MathQuestion& CurrentQuestion() const noexcept { return currentQuestion_; }
    const std::array<StageDoorOption, 3>& StageDoors() const noexcept { return stageDoors_; }
    int FindStageDoorIndex(Vec2i cell) const noexcept;
    float WrongAnswerFlash() const noexcept { return wrongAnswerFlash_; }
    float StageClearedFlash() const noexcept { return stageClearedFlash_; }
    bool WasWrongDoorDeath() const noexcept { return wrongDoorDeath_; }
    int LoadedQuestionCount() const noexcept { return questionManager_.LoadedCount(); }

private:
    WorldMap map_;
    PlayerLogic player_;
    KrasueAI monster_;
    std::vector<CollectibleSpawn> collectibles_;

    QuestionManager questionManager_;
    MathQuestion currentQuestion_{};
    std::array<StageDoorOption, 3> stageDoors_{};
    bool hasMathStages_ = false;
    int currentStage_ = 1;
    int stagesCompleted_ = 0;
    int wrongAttempts_ = 0;
    float wrongAnswerFlash_ = 0.0f;
    float stageClearedFlash_ = 0.0f;
    bool wrongDoorDeath_ = false;

    int bagsCollected_ = 0;
    int totalBags_ = 0;
    int eyeCharges_ = 0;
    int eyesUsed_ = 0;
    float eyeVisionTimer_ = 0.0f;
    bool exitUnlocked_ = false;
    float elapsedTime_ = 0.0f;
    GameOutcome outcome_ = GameOutcome::Playing;

    void InitializeStateFromMap();
    void SetupStage(int stage);
};

} // namespace eyes

