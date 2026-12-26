#ifndef GAME2D_ENGINE_AUDIO_AUDIO_HPP_
#define GAME2D_ENGINE_AUDIO_AUDIO_HPP_

#include "engine/Common.hpp"
#include "engine/Error.hpp"

#include <SDL3/SDL_atomic.h>
#include <SDL3/SDL_audio.h>

#include <atomic>

namespace game2d {

// Procedural sound effects rendered through an SDL3 audio stream callback.
// If no audio device is available, Init still succeeds and playback is silent.
class Audio : public NonCopyable {
public:
    Audio() = default;
    ~Audio();

    Error Init();
    Error DeInit();

    void PlayShoot();
    void PlayHit();
    void PlayDash();
    void PlayHurt();
    void PlayPickup();

private:
    enum class SoundType {
        SHOOT = 0,
        HIT = 1,
        DASH = 2,
        HURT = 3,
        PICKUP = 4,
    };

    struct Voice {
        bool active = false;
        float phase = 0.0f;
        float frequency = 0.0f;
        float elapsed = 0.0f;
        float duration = 0.0f;
        SoundType type = SoundType::SHOOT;
    };

    void TriggerVoice(SoundType type, float frequency, float duration);
    static void SDLCALL AudioCallback(void* userdata, SDL_AudioStream* stream, int additionalAmount, int totalAmount);

    SDL_AudioStream* m_stream = nullptr;
    SDL_AudioDeviceID m_device = 0;
    SDL_AudioSpec m_spec{};
    Voice m_voices[8]{};
    std::atomic<unsigned> m_voiceCursor{0};
    SDL_SpinLock m_voiceLock = 0;
};

}  // namespace game2d

#endif  // GAME2D_ENGINE_AUDIO_AUDIO_HPP_
