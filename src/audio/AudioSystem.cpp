#include "audio/AudioSystem.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace eyes {

namespace {

constexpr int kSampleRate = 44100;
constexpr float kTwoPi = 6.28318530718f;

Sound BuildSoundFromFloatSamples(const std::vector<float>& samples) {
    std::vector<std::int16_t> pcm(samples.size());
    for (std::size_t i = 0; i < samples.size(); ++i) {
        const float clamped = std::clamp(samples[i], -1.0f, 1.0f);
        pcm[i] = static_cast<std::int16_t>(clamped * 32767.0f);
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

float NoiseSample(std::size_t idx) noexcept {
    const std::uint32_t h = FastHash(static_cast<std::uint32_t>(idx));
    return (static_cast<float>(h & 0xFFFFu) / 32767.5f) - 1.0f;
}

Sound SynthFootstep() {
    const std::size_t count = static_cast<std::size_t>(kSampleRate * 0.11f);
    std::vector<float> s(count);
    for (std::size_t i = 0; i < count; ++i) {
        const float t = static_cast<float>(i) / kSampleRate;
        const float env = std::exp(-t * 36.0f);
        const float thump = std::sin(kTwoPi * (95.0f - t * 240.0f) * t);
        s[i] = (thump * 0.65f + NoiseSample(i) * 0.25f) * env * 0.55f;
    }
    return BuildSoundFromFloatSamples(s);
}

Sound SynthBagPickup() {
    const std::size_t count = static_cast<std::size_t>(kSampleRate * 0.28f);
    std::vector<float> s(count);
    for (std::size_t i = 0; i < count; ++i) {
        const float t = static_cast<float>(i) / kSampleRate;
        const float env = std::exp(-t * 10.0f);
        const float freq = (t < 0.09f) ? 660.0f : 880.0f;
        s[i] = (std::sin(kTwoPi * freq * t) + 0.35f * std::sin(kTwoPi * freq * 2.0f * t)) * env * 0.35f;
    }
    return BuildSoundFromFloatSamples(s);
}

Sound SynthEyePickup() {
    const std::size_t count = static_cast<std::size_t>(kSampleRate * 0.45f);
    std::vector<float> s(count);
    for (std::size_t i = 0; i < count; ++i) {
        const float t = static_cast<float>(i) / kSampleRate;
        const float env = std::sin(std::min(1.0f, t * 8.0f) * 1.57f) * std::exp(-t * 4.5f);
        s[i] = (std::sin(kTwoPi * 392.0f * t) + std::sin(kTwoPi * 587.3f * t) * 0.7f) * env * 0.35f;
    }
    return BuildSoundFromFloatSamples(s);
}

Sound SynthEyeActivate() {
    const std::size_t count = static_cast<std::size_t>(kSampleRate * 0.65f);
    std::vector<float> s(count);
    for (std::size_t i = 0; i < count; ++i) {
        const float t = static_cast<float>(i) / kSampleRate;
        const float env = std::exp(-t * 3.8f);
        const float sweep = 140.0f + 420.0f * (1.0f - t);
        s[i] = (std::sin(kTwoPi * sweep * t) * 0.55f + std::sin(kTwoPi * 72.0f * t) * 0.45f) * env * 0.5f;
    }
    return BuildSoundFromFloatSamples(s);
}

Sound SynthDoorCreak() {
    const std::size_t count = static_cast<std::size_t>(kSampleRate * 0.35f);
    std::vector<float> s(count);
    for (std::size_t i = 0; i < count; ++i) {
        const float t = static_cast<float>(i) / kSampleRate;
        const float env = std::sin((t / 0.35f) * 3.14159f);
        const float f = 145.0f + std::sin(t * 28.0f) * 28.0f;
        s[i] = (std::sin(kTwoPi * f * t) * 0.5f + NoiseSample(i) * 0.15f) * env * 0.38f;
    }
    return BuildSoundFromFloatSamples(s);
}

Sound SynthHeartbeat() {
    const std::size_t count = static_cast<std::size_t>(kSampleRate * 0.36f);
    std::vector<float> s(count);
    for (std::size_t i = 0; i < count; ++i) {
        const float t = static_cast<float>(i) / kSampleRate;
        const float lub = std::exp(-t * 32.0f) * std::sin(kTwoPi * 58.0f * t);
        const float t2 = t - 0.14f;
        const float dub = (t2 > 0.0f) ? std::exp(-t2 * 36.0f) * std::sin(kTwoPi * 52.0f * t2) * 0.8f : 0.0f;
        s[i] = (lub + dub) * 0.85f;
    }
    return BuildSoundFromFloatSamples(s);
}

Sound SynthSpotted() {
    const std::size_t count = static_cast<std::size_t>(kSampleRate * 0.55f);
    std::vector<float> s(count);
    for (std::size_t i = 0; i < count; ++i) {
        const float t = static_cast<float>(i) / kSampleRate;
        const float env = std::exp(-t * 4.2f);
        const float dissonant = std::sin(kTwoPi * 698.0f * t) + std::sin(kTwoPi * 740.0f * t) +
                                std::sin(kTwoPi * 185.0f * t);
        s[i] = dissonant * 0.25f * env;
    }
    return BuildSoundFromFloatSamples(s);
}

Sound SynthJumpscare() {
    const std::size_t count = static_cast<std::size_t>(kSampleRate * 0.95f);
    std::vector<float> s(count);
    for (std::size_t i = 0; i < count; ++i) {
        const float t = static_cast<float>(i) / kSampleRate;
        const float env = std::exp(-t * 2.2f);
        const float shriek = std::sin(kTwoPi * (880.0f + std::sin(t * 55.0f) * 140.0f) * t) +
                             std::sin(kTwoPi * 932.0f * t) +
                             std::sin(kTwoPi * 68.0f * t);
        s[i] = std::tanh((shriek * 0.45f + NoiseSample(i) * 0.65f) * env * 1.6f) * 0.75f;
    }
    return BuildSoundFromFloatSamples(s);
}

Sound SynthAmbientDrone() {
    const std::size_t count = static_cast<std::size_t>(kSampleRate * 3.0f);
    std::vector<float> s(count);
    for (std::size_t i = 0; i < count; ++i) {
        const float t = static_cast<float>(i) / kSampleRate;
        // Integer cycle counts over 3.0s ensure zero click when looping.
        const float drone = std::sin(kTwoPi * 48.0f * t) * 0.45f +
                            std::sin(kTwoPi * 72.0f * t) * 0.25f +
                            std::sin(kTwoPi * 110.0f * t) * 0.12f;
        const float swell = 0.7f + 0.3f * std::sin(kTwoPi * (1.0f / 3.0f) * t);
        s[i] = drone * swell * 0.16f;
    }
    return BuildSoundFromFloatSamples(s);
}

} // namespace

AudioSystem::~AudioSystem() {
    Shutdown();
}

Sound AudioSystem::LoadOrSynthesize(const char* overridePath, Sound (*synthFn)()) {
    if (FileExists(overridePath)) {
        Sound s = LoadSound(overridePath);
        if (IsSoundValid(s)) {
            return s;
        }
    }
    return synthFn();
}

bool AudioSystem::Initialize() {
    InitAudioDevice();
    if (!IsAudioDeviceReady()) {
        initialized_ = false;
        return false;
    }

    footstep_ = LoadOrSynthesize("assets/audio/footstep.wav", SynthFootstep);
    bagPickup_ = LoadOrSynthesize("assets/audio/bag.wav", SynthBagPickup);
    eyePickup_ = LoadOrSynthesize("assets/audio/eye_pickup.wav", SynthEyePickup);
    eyeActivate_ = LoadOrSynthesize("assets/audio/eye_activate.wav", SynthEyeActivate);
    doorCreak_ = LoadOrSynthesize("assets/audio/door.wav", SynthDoorCreak);
    heartbeat_ = LoadOrSynthesize("assets/audio/heartbeat.wav", SynthHeartbeat);
    spotted_ = LoadOrSynthesize("assets/audio/spotted.wav", SynthSpotted);
    jumpscare_ = LoadOrSynthesize("assets/audio/jumpscare.wav", SynthJumpscare);
    ambientDrone_ = LoadOrSynthesize("assets/audio/ambient.wav", SynthAmbientDrone);

    SetSoundVolume(footstep_, 0.45f);
    SetSoundVolume(ambientDrone_, 0.45f);
    initialized_ = true;
    return true;
}

void AudioSystem::Shutdown() {
    if (!initialized_) {
        return;
    }
    StopLoops();
    if (IsSoundValid(footstep_)) UnloadSound(footstep_);
    if (IsSoundValid(bagPickup_)) UnloadSound(bagPickup_);
    if (IsSoundValid(eyePickup_)) UnloadSound(eyePickup_);
    if (IsSoundValid(eyeActivate_)) UnloadSound(eyeActivate_);
    if (IsSoundValid(doorCreak_)) UnloadSound(doorCreak_);
    if (IsSoundValid(heartbeat_)) UnloadSound(heartbeat_);
    if (IsSoundValid(spotted_)) UnloadSound(spotted_);
    if (IsSoundValid(jumpscare_)) UnloadSound(jumpscare_);
    if (IsSoundValid(ambientDrone_)) UnloadSound(ambientDrone_);

    CloseAudioDevice();
    initialized_ = false;
}

void AudioSystem::UpdatePlaying(const SimulationEvents& events, float threatLevel, float dt) {
    if (!initialized_) {
        return;
    }

    if (!IsSoundPlaying(ambientDrone_)) {
        PlaySound(ambientDrone_);
    }

    if (events.footstep) PlaySound(footstep_);
    if (events.collectedBag || events.mathCorrect || events.exitJustUnlocked) PlaySound(bagPickup_);
    if (events.collectedEye) PlaySound(eyePickup_);
    if (events.activatedEye) PlaySound(eyeActivate_);
    if (events.doorToggled || events.monsterOpenedDoor) PlaySound(doorCreak_);
    if (events.monsterSpottedPlayer || events.mathWrong) PlaySound(spotted_);

    if (threatLevel > 0.18f) {
        heartbeatTimer_ -= dt;
        if (heartbeatTimer_ <= 0.0f) {
            SetSoundVolume(heartbeat_, 0.35f + threatLevel * 0.65f);
            PlaySound(heartbeat_);
            heartbeatTimer_ = Lerp(1.05f, 0.34f, threatLevel);
        }
    } else {
        heartbeatTimer_ = 0.0f;
    }
}

void AudioSystem::PlayJumpscare() {
    if (!initialized_) {
        return;
    }
    StopLoops();
    PlaySound(jumpscare_);
}

void AudioSystem::StopLoops() {
    if (!initialized_) {
        return;
    }
    if (IsSoundPlaying(ambientDrone_)) {
        StopSound(ambientDrone_);
    }
}

} // namespace eyes

