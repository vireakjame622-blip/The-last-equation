#include "audio/AudioManager.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace tle {

namespace {

constexpr int kSampleRate = 44100;
constexpr float kTwoPi = 6.28318530718f;

Sound BuildSound(const std::vector<float>& samples) {
    std::vector<std::int16_t> pcm(samples.size());
    for (std::size_t i = 0; i < samples.size(); ++i) {
        pcm[i] = static_cast<std::int16_t>(std::clamp(samples[i], -1.0f, 1.0f) * 32767.0f);
    }
    Wave wave{};
    wave.frameCount = static_cast<unsigned int>(pcm.size());
    wave.sampleRate = kSampleRate;
    wave.sampleSize = 16;
    wave.channels = 1;
    wave.data = pcm.data();
    return LoadSoundFromWave(wave);
}

std::uint32_t FastHash(std::uint32_t x) noexcept {
    x ^= x >> 16;
    x *= 0x7feb352du;
    x ^= x >> 15;
    x *= 0x846ca68bu;
    x ^= x >> 16;
    return x;
}

float Noise(std::size_t i) noexcept {
    return (static_cast<float>(FastHash(static_cast<std::uint32_t>(i)) & 0xFFFFu) / 32767.5f) - 1.0f;
}

Sound SynthFootstep() {
    const std::size_t n = static_cast<std::size_t>(kSampleRate * 0.11f);
    std::vector<float> s(n);
    for (std::size_t i = 0; i < n; ++i) {
        const float t = static_cast<float>(i) / kSampleRate;
        const float env = std::exp(-t * 36.0f);
        s[i] = (std::sin(kTwoPi * (92.0f - t * 230.0f) * t) * 0.65f + Noise(i) * 0.25f) * env * 0.5f;
    }
    return BuildSound(s);
}

Sound SynthDoorCreak() {
    const std::size_t n = static_cast<std::size_t>(kSampleRate * 0.42f);
    std::vector<float> s(n);
    for (std::size_t i = 0; i < n; ++i) {
        const float t = static_cast<float>(i) / kSampleRate;
        const float env = std::sin(std::min(1.0f, t * 8.0f) * 1.57f) * std::exp(-t * 3.8f);
        const float f = 140.0f + 95.0f * std::sin(t * 24.0f);
        s[i] = (std::sin(kTwoPi * f * t) * 0.55f + Noise(i) * 0.18f) * env * 0.45f;
    }
    return BuildSound(s);
}

Sound SynthDoorSlam() {
    const std::size_t n = static_cast<std::size_t>(kSampleRate * 0.36f);
    std::vector<float> s(n);
    for (std::size_t i = 0; i < n; ++i) {
        const float t = static_cast<float>(i) / kSampleRate;
        const float env = std::exp(-t * 14.0f);
        s[i] = (std::sin(kTwoPi * 68.0f * t) * 0.75f + Noise(i) * 0.55f) * env * 0.8f;
    }
    return BuildSound(s);
}

Sound SynthStageClear() {
    const std::size_t n = static_cast<std::size_t>(kSampleRate * 0.35f);
    std::vector<float> s(n);
    for (std::size_t i = 0; i < n; ++i) {
        const float t = static_cast<float>(i) / kSampleRate;
        const float env = std::exp(-t * 6.5f);
        const float f = (t < 0.14f) ? 440.0f : 554.37f;
        s[i] = std::sin(kTwoPi * f * t) * env * 0.28f;
    }
    return BuildSound(s);
}

Sound SynthGhostAppear() {
    const std::size_t n = static_cast<std::size_t>(kSampleRate * 0.9f);
    std::vector<float> s(n);
    for (std::size_t i = 0; i < n; ++i) {
        const float t = static_cast<float>(i) / kSampleRate;
        const float env = std::sin(std::min(1.0f, t * 4.0f) * 1.57f) * std::exp(-t * 1.8f);
        const float f = 98.0f + std::sin(t * 12.0f) * 14.0f;
        s[i] = (std::sin(kTwoPi * f * t) * 0.6f + Noise(i) * 0.35f) * env * 0.55f;
    }
    return BuildSound(s);
}

Sound SynthJumpscare() {
    const std::size_t n = static_cast<std::size_t>(kSampleRate * 1.15f);
    std::vector<float> s(n);
    for (std::size_t i = 0; i < n; ++i) {
        const float t = static_cast<float>(i) / kSampleRate;
        const float env = std::exp(-t * 1.9f);
        const float shriek = std::sin(kTwoPi * (560.0f + std::sin(t * 42.0f) * 180.0f) * t);
        const float bass = std::sin(kTwoPi * 72.0f * t);
        s[i] = std::clamp((shriek * 0.55f + bass * 0.45f + Noise(i) * 0.45f) * env, -0.95f, 0.95f);
    }
    return BuildSound(s);
}

Sound SynthVictory() {
    const std::size_t n = static_cast<std::size_t>(kSampleRate * 0.85f);
    std::vector<float> s(n);
    for (std::size_t i = 0; i < n; ++i) {
        const float t = static_cast<float>(i) / kSampleRate;
        const float env = std::exp(-t * 3.0f);
        const float f = (t < 0.25f) ? 523.25f : ((t < 0.5f) ? 659.25f : 783.99f);
        s[i] = std::sin(kTwoPi * f * t) * env * 0.35f;
    }
    return BuildSound(s);
}

Sound SynthAmbientDrone() {
    const std::size_t n = static_cast<std::size_t>(kSampleRate * 3.0f);
    std::vector<float> s(n);
    for (std::size_t i = 0; i < n; ++i) {
        const float t = static_cast<float>(i) / kSampleRate;
        const float env = std::sin((t / 3.0f) * 3.14159f);
        const float d1 = std::sin(kTwoPi * 52.0f * t);
        const float d2 = std::sin(kTwoPi * 77.5f * t) * 0.5f;
        s[i] = (d1 + d2 + Noise(i) * 0.08f) * env * 0.16f;
    }
    return BuildSound(s);
}

} // namespace

void AudioManager::Initialize() {
    if (initialized_) return;
    InitAudioDevice();
    if (!IsAudioDeviceReady()) return;

    sfxFootstep_ = SynthFootstep();
    sfxDoorOpen_ = SynthDoorCreak();
    sfxDoorSlam_ = SynthDoorSlam();
    sfxStageClear_ = SynthStageClear();
    sfxGhostAppear_ = SynthGhostAppear();
    sfxJumpscare_ = SynthJumpscare();
    sfxVictory_ = SynthVictory();
    sfxAmbientDrone_ = SynthAmbientDrone();

    SetMasterVolume(masterVolume_);
    initialized_ = true;
}

void AudioManager::Shutdown() {
    if (!initialized_) return;
    StopLoops();
    UnloadSound(sfxFootstep_);
    UnloadSound(sfxDoorOpen_);
    UnloadSound(sfxDoorSlam_);
    UnloadSound(sfxStageClear_);
    UnloadSound(sfxGhostAppear_);
    UnloadSound(sfxJumpscare_);
    UnloadSound(sfxVictory_);
    UnloadSound(sfxAmbientDrone_);
    CloseAudioDevice();
    initialized_ = false;
}

void AudioManager::SetMasterVolumeLevel(float volume) noexcept {
    masterVolume_ = std::clamp(volume, 0.0f, 1.0f);
    if (initialized_) {
        SetMasterVolume(masterVolume_);
    }
}

void AudioManager::StopLoops() {
    if (!initialized_) return;
    StopSound(sfxAmbientDrone_);
}

void AudioManager::Update(const StepEvents& events, bool inHauntedRoom, float dt) {
    if (!initialized_) return;

    ambientTimer_ -= dt;
    if (!inHauntedRoom && ambientTimer_ <= 0.0f && !IsSoundPlaying(sfxAmbientDrone_)) {
        PlaySound(sfxAmbientDrone_);
        ambientTimer_ = 2.8f;
    }

    if (events.footstep) PlaySound(sfxFootstep_);
    if (events.doorOpened) PlaySound(sfxDoorOpen_);
    if (events.doorSlammed) PlaySound(sfxDoorSlam_);
    if (events.enteredSafeCorridor) PlaySound(sfxStageClear_);
    if (events.ghostAppeared) PlaySound(sfxGhostAppear_);
    if (events.ghostAttackStarted) PlaySound(sfxJumpscare_);
    if (events.escaped) PlaySound(sfxVictory_);
}

} // namespace tle
