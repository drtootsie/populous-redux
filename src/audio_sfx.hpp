#pragma once

#if __has_include(<SDL2/SDL.h>)
#include <SDL2/SDL.h>
#else
#include <SDL.h>
#endif

#if __has_include(<SDL2/SDL_mixer.h>)
#include <SDL2/SDL_mixer.h>
#define POPULOUS_HAS_SDL2_MIXER 1
#elif __has_include(<SDL_mixer.h>)
#include <SDL_mixer.h>
#define POPULOUS_HAS_SDL2_MIXER 1
#else
#define POPULOUS_HAS_SDL2_MIXER 0
#endif

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace populous {

enum class SfxId : std::size_t {
    TerrainRaise = 0,
    TerrainLower = 1,
    Thunder = 2,
    Prayer = 3,
    MiracleCast = 4,
    MenuMove = 5,
    MenuConfirm = 6,
    Count = 7
};

inline std::vector<std::int16_t> synthesizeSfxSamples(SfxId id, int sampleRate = 22050) {
    constexpr float kTwoPi = 6.28318530717958647692f;
    float durationSec = 0.14f;
    switch (id) {
        case SfxId::TerrainRaise: durationSec = 0.14f; break;
        case SfxId::TerrainLower: durationSec = 0.14f; break;
        case SfxId::Thunder: durationSec = 0.36f; break;
        case SfxId::Prayer: durationSec = 0.28f; break;
        case SfxId::MiracleCast: durationSec = 0.24f; break;
        case SfxId::MenuMove: durationSec = 0.05f; break;
        case SfxId::MenuConfirm: durationSec = 0.12f; break;
        case SfxId::Count: break;
    }

    const std::size_t count = static_cast<std::size_t>(std::max(1, static_cast<int>(durationSec * sampleRate)));
    std::vector<std::int16_t> samples(count, 0);
    std::uint32_t rng = 0x9E3779B9u + static_cast<std::uint32_t>(id) * 1013u;

    for (std::size_t i = 0; i < count; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(sampleRate);
        const float u = static_cast<float>(i) / static_cast<float>(count);
        const float env = std::sin(std::min(1.0f, u * 8.0f) * 1.5707963f) * (1.0f - u);
        float s = 0.0f;

        switch (id) {
            case SfxId::TerrainRaise: {
                const float freq = 150.0f + 220.0f * u;
                s = std::sin(kTwoPi * freq * t) * 0.45f;
                break;
            }
            case SfxId::TerrainLower: {
                const float freq = 260.0f - 150.0f * u;
                s = std::sin(kTwoPi * freq * t) * 0.45f;
                break;
            }
            case SfxId::Thunder: {
                rng = rng * 1664525u + 1013904223u;
                const float noise = (static_cast<float>(static_cast<std::int32_t>(rng)) / 2147483648.0f);
                const float rumble = std::sin(kTwoPi * (55.0f - 20.0f * u) * t);
                s = (noise * 0.45f + rumble * 0.55f) * 0.55f;
                break;
            }
            case SfxId::Prayer: {
                const float f1 = std::sin(kTwoPi * 523.25f * t);
                const float f2 = std::sin(kTwoPi * 659.25f * t);
                const float f3 = std::sin(kTwoPi * 783.99f * t);
                s = (f1 * 0.45f + f2 * 0.35f + f3 * 0.25f) * 0.35f;
                break;
            }
            case SfxId::MiracleCast: {
                const float freq = 330.0f + 330.0f * std::sin(u * 3.1415926f);
                s = (std::sin(kTwoPi * freq * t) * 0.6f + std::sin(kTwoPi * freq * 1.5f * t) * 0.4f) * 0.38f;
                break;
            }
            case SfxId::MenuMove: {
                s = std::sin(kTwoPi * 680.0f * t) * 0.28f;
                break;
            }
            case SfxId::MenuConfirm: {
                const float freq = (u < 0.45f) ? 523.25f : 783.99f;
                s = std::sin(kTwoPi * freq * t) * 0.35f;
                break;
            }
            case SfxId::Count:
                break;
        }

        const float clamped = std::clamp(s * env, -1.0f, 1.0f);
        samples[i] = static_cast<std::int16_t>(clamped * 28000.0f);
    }
    return samples;
}

inline std::vector<std::uint8_t> buildWavBuffer(const std::vector<std::int16_t>& pcm, int sampleRate = 22050) {
    const std::uint32_t dataBytes = static_cast<std::uint32_t>(pcm.size() * sizeof(std::int16_t));
    const std::uint32_t riffSize = 36u + dataBytes;
    std::vector<std::uint8_t> wav;
    wav.reserve(44 + dataBytes);

    auto pushBytes = [&](const char* str, std::size_t n) {
        for (std::size_t i = 0; i < n; ++i) wav.push_back(static_cast<std::uint8_t>(str[i]));
    };
    auto pushU32 = [&](std::uint32_t v) {
        wav.push_back(static_cast<std::uint8_t>(v & 0xFFu));
        wav.push_back(static_cast<std::uint8_t>((v >> 8) & 0xFFu));
        wav.push_back(static_cast<std::uint8_t>((v >> 16) & 0xFFu));
        wav.push_back(static_cast<std::uint8_t>((v >> 24) & 0xFFu));
    };
    auto pushU16 = [&](std::uint16_t v) {
        wav.push_back(static_cast<std::uint8_t>(v & 0xFFu));
        wav.push_back(static_cast<std::uint8_t>((v >> 8) & 0xFFu));
    };

    pushBytes("RIFF", 4);
    pushU32(riffSize);
    pushBytes("WAVE", 4);
    pushBytes("fmt ", 4);
    pushU32(16);
    pushU16(1); // PCM
    pushU16(1); // Mono
    pushU32(static_cast<std::uint32_t>(sampleRate));
    pushU32(static_cast<std::uint32_t>(sampleRate * 2));
    pushU16(2);
    pushU16(16);
    pushBytes("data", 4);
    pushU32(dataBytes);

    for (std::int16_t sample : pcm) {
        const std::uint16_t u = static_cast<std::uint16_t>(sample);
        wav.push_back(static_cast<std::uint8_t>(u & 0xFFu));
        wav.push_back(static_cast<std::uint8_t>((u >> 8) & 0xFFu));
    }
    return wav;
}

class AudioSfxEngine {
public:
    bool init() {
        if (initialized_) return true;
        if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
            return false;
        }

#if POPULOUS_HAS_SDL2_MIXER
        if (Mix_OpenAudio(22050, AUDIO_S16LSB, 1, 1024) == 0) {
            Mix_AllocateChannels(8);
            for (std::size_t i = 0; i < static_cast<std::size_t>(SfxId::Count); ++i) {
                const auto pcm = synthesizeSfxSamples(static_cast<SfxId>(i), 22050);
                const auto wav = buildWavBuffer(pcm, 22050);
                SDL_RWops* rw = SDL_RWFromConstMem(wav.data(), static_cast<int>(wav.size()));
                if (rw) {
                    chunks_[i] = Mix_LoadWAV_RW(rw, 1);
                }
            }
            usingMixer_ = true;
            initialized_ = true;
            return true;
        }
#endif

        SDL_AudioSpec want{};
        want.freq = 22050;
        want.format = AUDIO_S16LSB;
        want.channels = 1;
        want.samples = 1024;
        deviceId_ = SDL_OpenAudioDevice(nullptr, 0, &want, nullptr, 0);
        if (deviceId_ == 0) {
            return false;
        }
        for (std::size_t i = 0; i < static_cast<std::size_t>(SfxId::Count); ++i) {
            pcmCache_[i] = synthesizeSfxSamples(static_cast<SfxId>(i), 22050);
        }
        SDL_PauseAudioDevice(deviceId_, 0);
        initialized_ = true;
        return true;
    }

    void shutdown() {
        if (!initialized_) return;
#if POPULOUS_HAS_SDL2_MIXER
        if (usingMixer_) {
            for (auto*& chunk : chunks_) {
                if (chunk) {
                    Mix_FreeChunk(chunk);
                    chunk = nullptr;
                }
            }
            Mix_CloseAudio();
            usingMixer_ = false;
        }
#endif
        if (deviceId_ != 0) {
            SDL_CloseAudioDevice(deviceId_);
            deviceId_ = 0;
        }
        initialized_ = false;
    }

    void setMuted(bool muted) noexcept {
        muted_ = muted;
    }

    bool isMuted() const noexcept {
        return muted_;
    }

    void play(SfxId id) {
        if (!initialized_ || muted_) return;
        const std::size_t idx = static_cast<std::size_t>(id);
        if (idx >= static_cast<std::size_t>(SfxId::Count)) return;

#if POPULOUS_HAS_SDL2_MIXER
        if (usingMixer_ && chunks_[idx]) {
            Mix_PlayChannel(-1, chunks_[idx], 0);
            return;
        }
#endif
        if (deviceId_ != 0 && !pcmCache_[idx].empty()) {
            // Avoid unbounded queue buildup if spammed.
            if (SDL_GetQueuedAudioSize(deviceId_) > 22050 * 2) {
                SDL_ClearQueuedAudio(deviceId_);
            }
            SDL_QueueAudio(
                deviceId_,
                pcmCache_[idx].data(),
                static_cast<std::uint32_t>(pcmCache_[idx].size() * sizeof(std::int16_t)));
        }
    }

private:
    bool initialized_ = false;
    bool muted_ = false;
#if POPULOUS_HAS_SDL2_MIXER
    bool usingMixer_ = false;
    std::array<Mix_Chunk*, static_cast<std::size_t>(SfxId::Count)> chunks_{};
#endif
    SDL_AudioDeviceID deviceId_ = 0;
    std::array<std::vector<std::int16_t>, static_cast<std::size_t>(SfxId::Count)> pcmCache_{};
};

} // namespace populous
