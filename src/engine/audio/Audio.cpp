#include "engine/audio/Audio.hpp"

#include <SDL3/SDL_log.h>

#include <cmath>

namespace game2d {
namespace {

constexpr int kSampleRate = 44100;
constexpr int kVoiceCount = 8;
constexpr int kFramesPerChunk = 64;

}  // namespace

Audio::~Audio() { DeInit(); }

Error Audio::Init() {
    m_spec.format = SDL_AUDIO_F32;
    m_spec.channels = 1;
    m_spec.freq = kSampleRate;

    m_stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &m_spec, AudioCallback, this);
    if (!m_stream) {
        SDL_Log("Audio: no playback device, running silent: %s", SDL_GetError());
        return SUCCESS;
    }

    m_device = SDL_GetAudioStreamDevice(m_stream);
    SDL_ResumeAudioStreamDevice(m_stream);
    return SUCCESS;
}

Error Audio::DeInit() {
    if (m_stream) {
        SDL_DestroyAudioStream(m_stream);
        m_stream = nullptr;
    }
    m_device = 0;
    return SUCCESS;
}

void Audio::PlayShoot() { TriggerVoice(SoundType::SHOOT, 860.0f, 0.11f); }

void Audio::PlayHit() { TriggerVoice(SoundType::HIT, 460.0f, 0.16f); }

void Audio::PlayDash() { TriggerVoice(SoundType::DASH, 320.0f, 0.14f); }

void Audio::PlayHurt() { TriggerVoice(SoundType::HURT, 180.0f, 0.24f); }

void Audio::PlayPickup() { TriggerVoice(SoundType::PICKUP, 660.0f, 0.18f); }

void Audio::TriggerVoice(SoundType type, float frequency, float duration) {
    const unsigned index = m_voiceCursor.fetch_add(1) % static_cast<unsigned>(kVoiceCount);
    SDL_LockSpinlock(&m_voiceLock);
    Voice& voice = m_voices[index];
    voice.active = true;
    voice.phase = 0.0f;
    voice.frequency = frequency;
    voice.elapsed = 0.0f;
    voice.duration = duration;
    voice.type = type;
    SDL_UnlockSpinlock(&m_voiceLock);
}

void SDLCALL Audio::AudioCallback(void* userdata, SDL_AudioStream* stream, int additionalAmount, int totalAmount) {
    (void)totalAmount;
    Audio* self = static_cast<Audio*>(userdata);
    if (!self || !stream || additionalAmount <= 0) {
        return;
    }

    const int bytesPerFrame = static_cast<int>(sizeof(float)) * self->m_spec.channels;
    if (bytesPerFrame <= 0) {
        return;
    }

    const float sampleStep = 1.0f / static_cast<float>(self->m_spec.freq);
    float buffer[kFramesPerChunk];
    int remainingFrames = additionalAmount / bytesPerFrame;

    while (remainingFrames > 0) {
        const int frames = remainingFrames < kFramesPerChunk ? remainingFrames : kFramesPerChunk;

        SDL_LockSpinlock(&self->m_voiceLock);
        for (int frame = 0; frame < frames; ++frame) {
            float sample = 0.0f;
            for (int i = 0; i < kVoiceCount; ++i) {
                Voice& voice = self->m_voices[i];
                if (!voice.active) {
                    continue;
                }
                if (voice.elapsed >= voice.duration) {
                    voice.active = false;
                    continue;
                }

                const float progress = voice.elapsed / voice.duration;
                float value = 0.0f;
                if (voice.type == SoundType::SHOOT) {
                    const float freq = voice.frequency * (1.0f - 0.55f * progress);
                    voice.phase += freq * sampleStep;
                    voice.phase -= std::floor(voice.phase);
                    value = (voice.phase < 0.5f ? 0.35f : -0.35f) * std::exp(-6.0f * progress);
                } else if (voice.type == SoundType::HIT) {
                    voice.phase += voice.frequency * sampleStep;
                    voice.phase -= std::floor(voice.phase);
                    value = 0.45f * std::sin(voice.phase * 6.2831853f) * std::exp(-5.0f * progress);
                } else if (voice.type == SoundType::DASH) {
                    const float freq = voice.frequency * (1.0f + 1.4f * progress);
                    voice.phase += freq * sampleStep;
                    voice.phase -= std::floor(voice.phase);
                    value = 0.35f * std::sin(voice.phase * 6.2831853f) * std::exp(-4.0f * progress);
                } else if (voice.type == SoundType::PICKUP) {
                    // Rising chime: a short upward sine sweep with a soft exponential decay.
                    const float freq = voice.frequency * (1.0f + 0.8f * progress);
                    voice.phase += freq * sampleStep;
                    voice.phase -= std::floor(voice.phase);
                    value = 0.3f * std::sin(voice.phase * 6.2831853f) * std::exp(-3.0f * progress);
                } else {
                    const float freq = voice.frequency * (1.0f - 0.45f * progress);
                    voice.phase += freq * sampleStep;
                    voice.phase -= std::floor(voice.phase);
                    value = (voice.phase < 0.5f ? 0.45f : -0.45f) * std::exp(-4.5f * progress);
                }

                voice.elapsed += sampleStep;
                sample += value;
            }
            buffer[frame] = sample > 1.0f ? 1.0f : (sample < -1.0f ? -1.0f : sample);
        }
        SDL_UnlockSpinlock(&self->m_voiceLock);

        SDL_PutAudioStreamData(stream, buffer, frames * bytesPerFrame);
        remainingFrames -= frames;
    }
}

}  // namespace game2d
