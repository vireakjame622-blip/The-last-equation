#pragma once

#include "core/LevelManager.hpp"
#include "raylib.h"

namespace tle {

/// Manages procedural horror ambience, door sounds, footsteps, ghost cues, and jumpscare audio.
class AudioManager {
public:
    void Initialize();
    void Shutdown();

    void SetMasterVolumeLevel(float volume) noexcept;
    float MasterVolumeLevel() const noexcept { return masterVolume_; }

    void Update(const StepEvents& events, bool inHauntedRoom, float dt);
    void StopLoops();

private:
    bool initialized_ = false;
    float masterVolume_ = 0.85f;
    float ambientTimer_ = 0.0f;

    Sound sfxFootstep_{};
    Sound sfxDoorOpen_{};
    Sound sfxDoorSlam_{};
    Sound sfxStageClear_{};
    Sound sfxGhostAppear_{};
    Sound sfxJumpscare_{};
    Sound sfxVictory_{};
    Sound sfxAmbientDrone_{};
};

} // namespace tle
