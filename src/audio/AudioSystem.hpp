#pragma once

#include "core/GameSimulation.hpp"
#include "raylib.h"

namespace eyes {

/// Manages procedural fallback horror audio (and optional .wav overrides) plus threat-scaled heartbeat.
class AudioSystem {
public:
    ~AudioSystem();

    bool Initialize();
    void Shutdown();

    void UpdatePlaying(const SimulationEvents& events, float threatLevel, float dt);
    void PlayJumpscare();
    void StopLoops();

private:
    bool initialized_ = false;
    float heartbeatTimer_ = 0.0f;

    Sound footstep_{};
    Sound bagPickup_{};
    Sound eyePickup_{};
    Sound eyeActivate_{};
    Sound doorCreak_{};
    Sound heartbeat_{};
    Sound spotted_{};
    Sound jumpscare_{};
    Sound ambientDrone_{};

    Sound LoadOrSynthesize(const char* overridePath, Sound (*synthFn)());
};

} // namespace eyes

