#include "SoundManager.hpp"
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace {
    // Limitatore dolce per massimizzare il volume sugli speaker del 3DS senza clipping
    inline s16 toBoostedPCM16(float sample, float gain = 1.65f) {
        float x = sample * gain;
        if (x > 1.0f) x = 1.0f;
        else if (x < -1.0f) x = -1.0f;
        return static_cast<s16>(x * 31500.0f);
    }
}

void SoundManager::init() {
    if (R_FAILED(ndspInit())) {
        initialized = false;
        return;
    }

    ndspSetOutputMode(NDSP_OUTPUT_STEREO);

    // Canali 0..4: Effetti sonori ad alto volume per gli speaker del 3DS
    for (int ch = 0; ch < SFX_CHANNELS; ch++) {
        ndspChnReset(ch);
        ndspChnSetInterp(ch, NDSP_INTERP_LINEAR);
        ndspChnSetRate(ch, 22050.0f);
        ndspChnSetFormat(ch, NDSP_FORMAT_MONO_PCM16);

        float mix[12] = {0};
        mix[0] = 1.0f;
        mix[1] = 1.0f;
        ndspChnSetMix(ch, mix);

        std::memset(&channelBufs[ch], 0, sizeof(ndspWaveBuf));
        channelBufs[ch].status = NDSP_WBUF_FREE;
    }

    // Canale 5: Musica di sottofondo ben udibile anche a metà volume dello slider
    ndspChnReset(BGM_CHANNEL);
    ndspChnSetInterp(BGM_CHANNEL, NDSP_INTERP_LINEAR);
    ndspChnSetRate(BGM_CHANNEL, 22050.0f);
    ndspChnSetFormat(BGM_CHANNEL, NDSP_FORMAT_MONO_PCM16);
    float bgmMix[12] = {0};
    bgmMix[0] = 0.85f;
    bgmMix[1] = 0.85f;
    ndspChnSetMix(BGM_CHANNEL, bgmMix);

    generateSamples(SFX_SHOOT,      22050, 0.08f);
    generateSamples(SFX_MUSHROOM,   22050, 0.05f);
    generateSamples(SFX_ENEMY_HIT,  22050, 0.14f);
    generateSamples(SFX_POWERUP,    22050, 0.24f);
    generateSamples(SFX_PLAYER_HIT, 22050, 0.42f);
    generateSamples(SFX_LEVEL_UP,   22050, 0.36f);
    generateSamples(SFX_FLEA,       22050, 0.34f);
    generateSamples(SFX_SCORPION,   22050, 0.38f);
    generateSamples(SFX_SPIDER,     22050, 0.28f);
    generateSamples(SFX_STEP,       22050, 0.045f);

    generateMusic(BGM_NORMAL, 22050);
    generateMusic(BGM_FRENZY, 22050);

    initialized = true;
}

void SoundManager::generateSamples(SoundEffect sfx, int sampleRate, float durationSec) {
    int numSamples = static_cast<int>(sampleRate * durationSec);
    size_t bufferSize = numSamples * sizeof(s16);

    s16* buf = static_cast<s16*>(linearAlloc(bufferSize));
    if (!buf) return;

    float phase = 0.0f;

    for (int i = 0; i < numSamples; i++) {
        float t = static_cast<float>(i) / static_cast<float>(numSamples);
        float env = 1.0f - t;
        float sample = 0.0f;

        if (sfx == SFX_SHOOT) {
            float freq = 1400.0f - 1120.0f * t;
            phase += freq / sampleRate;
            sample = (std::fmod(phase, 1.0f) < 0.5f ? 0.65f : -0.65f) * env;
        }
        else if (sfx == SFX_MUSHROOM) {
            float freq = 420.0f + 350.0f * t;
            phase += freq / sampleRate;
            sample = std::sin(phase * 6.28318f) * 0.72f * env;
        }
        else if (sfx == SFX_ENEMY_HIT) {
            float freq = 220.0f - 160.0f * t;
            phase += freq / sampleRate;
            float sq = (std::fmod(phase, 1.0f) < 0.5f) ? 0.55f : -0.55f;
            float noise = (static_cast<float>(std::rand() % 2000) / 1000.0f) - 1.0f;
            sample = (sq * 0.55f + noise * 0.45f) * env;
        }
        else if (sfx == SFX_POWERUP) {
            float freq = (t < 0.33f) ? 523.25f : ((t < 0.66f) ? 659.25f : 1046.50f);
            phase += freq / sampleRate;
            sample = (std::fmod(phase, 1.0f) < 0.5f ? 0.60f : -0.60f) * (1.0f - t * 0.45f);
        }
        else if (sfx == SFX_PLAYER_HIT) {
            float freq = 130.0f - 95.0f * t;
            phase += freq / sampleRate;
            float sq = (std::fmod(phase, 1.0f) < 0.5f) ? 0.55f : -0.55f;
            float noise = (static_cast<float>(std::rand() % 2000) / 1000.0f) - 1.0f;
            sample = (sq * 0.45f + noise * 0.55f) * env;
        }
        else if (sfx == SFX_LEVEL_UP) {
            float freq = 523.25f;
            if (t >= 0.72f)      freq = 1046.50f;
            else if (t >= 0.48f) freq = 783.99f;
            else if (t >= 0.24f) freq = 659.25f;

            phase += freq / sampleRate;
            float notePos = std::fmod(t, 0.24f) / 0.24f;
            float noteEnv = (t >= 0.72f) ? (1.0f - (t - 0.72f) / 0.28f) : (1.0f - notePos * 0.35f);
            sample = (std::fmod(phase, 1.0f) < 0.5f ? 0.60f : -0.60f) * noteEnv;
        }
        else if (sfx == SFX_FLEA) {
            float freq = 1850.0f - 1470.0f * t;
            phase += freq / sampleRate;
            sample = std::sin(phase * 6.28318f) * 0.65f * (1.0f - t * 0.35f);
        }
        else if (sfx == SFX_SCORPION) {
            float trill = std::sin(t * 28.0f * 6.28318f);
            float freq = 640.0f + 190.0f * trill;
            phase += freq / sampleRate;
            sample = (std::fmod(phase, 1.0f) < 0.35f ? 0.58f : -0.58f) * (1.0f - t * 0.3f);
        }
        else if (sfx == SFX_SPIDER) {
            float warble = std::sin(t * 42.0f * 6.28318f);
            float freq = 1250.0f + 300.0f * warble;
            phase += freq / sampleRate;
            float amp = std::sin(t * 3.14159f) * 0.55f;
            sample = std::sin(phase * 6.28318f) * amp;
        }
        else if (sfx == SFX_STEP) {
            float freq = 110.0f - 40.0f * t; // Leggermente più presente sugli speaker piccoli del 3DS
            phase += freq / sampleRate;
            float bass = 4.0f * std::fabs(std::fmod(phase, 1.0f) - 0.5f) - 1.0f;
            sample = bass * 0.60f * env;
        }

        buf[i] = toBoostedPCM16(sample, 1.55f);
    }

    DSP_FlushDataCache(buf, bufferSize);

    audioBuffers[sfx] = buf;
    audioSamples[sfx] = numSamples;
}

void SoundManager::generateMusic(MusicTrack track, int sampleRate) {
    const float normalNotes[16] = {
        220.00f, 329.63f, 261.63f, 329.63f,
        293.66f, 349.23f, 329.63f, 261.63f,
        220.00f, 329.63f, 392.00f, 329.63f,
        293.66f, 261.63f, 246.94f, 196.00f
    };

    const float frenzyNotes[16] = {
        220.00f, 440.00f, 233.08f, 466.16f,
        261.63f, 523.25f, 293.66f, 311.13f,
        329.63f, 659.25f, 311.13f, 293.66f,
        261.63f, 246.94f, 220.00f, 196.00f
    };

    float stepDuration = (track == BGM_FRENZY) ? 0.135f : 0.175f;
    int samplesPerStep = static_cast<int>(sampleRate * stepDuration);
    int totalSamples = samplesPerStep * 16;
    size_t bufferSize = totalSamples * sizeof(s16);

    s16* buf = static_cast<s16*>(linearAlloc(bufferSize));
    if (!buf) return;

    float phase = 0.0f;
    float bassPhase = 0.0f;
    const float* notes = (track == BGM_FRENZY) ? frenzyNotes : normalNotes;

    for (int step = 0; step < 16; step++) {
        float freq = notes[step];
        float bassFreq = freq * 0.5f;

        for (int s = 0; s < samplesPerStep; s++) {
            float st = static_cast<float>(s) / static_cast<float>(samplesPerStep);

            float env = 1.0f;
            if (st < 0.04f) {
                env = st / 0.04f;
            } else if (st > 0.78f) {
                env = 1.0f - ((st - 0.78f) / 0.22f);
            }
            if (env < 0.0f) env = 0.0f;

            phase += freq / sampleRate;
            bassPhase += bassFreq / sampleRate;

            float p = std::fmod(phase, 1.0f);
            float bp = std::fmod(bassPhase, 1.0f);

            float lead = (p < 0.25f) ? 0.62f : -0.62f;
            float bass = 4.0f * std::fabs(bp - 0.5f) - 1.0f;
            float sample = (lead * 0.60f + bass * 0.40f) * env;

            buf[step * samplesPerStep + s] = toBoostedPCM16(sample, 1.65f);
        }
    }

    int edgeSamples = 64;
    for (int i = 0; i < edgeSamples && i < totalSamples; i++) {
        float fade = static_cast<float>(i) / static_cast<float>(edgeSamples);
        buf[i] = static_cast<s16>(buf[i] * fade);
        buf[totalSamples - 1 - i] = static_cast<s16>(buf[totalSamples - 1 - i] * fade);
    }

    DSP_FlushDataCache(buf, bufferSize);
    bgmBuffers[track] = buf;
    bgmSamples[track] = totalSamples;
}

void SoundManager::play(SoundEffect sfx) {
    if (!initialized || audioMode == 2) return;
    if (sfx < 0 || sfx >= SFX_COUNT || !audioBuffers[sfx]) return;

    int ch = nextChannel;
    nextChannel = (nextChannel + 1) % SFX_CHANNELS;

    ndspChnWaveBufClear(ch);
    std::memset(&channelBufs[ch], 0, sizeof(ndspWaveBuf));
    channelBufs[ch].data_vaddr = audioBuffers[sfx];
    channelBufs[ch].nsamples = audioSamples[sfx];
    channelBufs[ch].looping = false;
    channelBufs[ch].status = NDSP_WBUF_FREE;

    ndspChnWaveBufAdd(ch, &channelBufs[ch]);
}

void SoundManager::setMusic(MusicTrack track) {
    if (!initialized) return;
    if (audioMode != 0) {
        stopMusic();
        return;
    }
    if (track == currentTrack) return;

    if (track < 0 || track >= BGM_COUNT || !bgmBuffers[track]) {
        stopMusic();
        return;
    }

    ndspChnWaveBufClear(BGM_CHANNEL);
    std::memset(&bgmWaveBuf, 0, sizeof(ndspWaveBuf));
    bgmWaveBuf.data_vaddr = bgmBuffers[track];
    bgmWaveBuf.nsamples = bgmSamples[track];
    bgmWaveBuf.looping = true;
    bgmWaveBuf.status = NDSP_WBUF_FREE;

    ndspChnWaveBufAdd(BGM_CHANNEL, &bgmWaveBuf);
    currentTrack = track;
}

void SoundManager::stopMusic() {
    if (!initialized || currentTrack == BGM_NONE) return;
    ndspChnWaveBufClear(BGM_CHANNEL);
    currentTrack = BGM_NONE;
}

void SoundManager::cleanup() {
    if (!initialized) return;

    stopMusic();
    for (int ch = 0; ch < SFX_CHANNELS; ch++) {
        ndspChnWaveBufClear(ch);
    }
    for (int i = 0; i < SFX_COUNT; i++) {
        if (audioBuffers[i]) {
            linearFree(audioBuffers[i]);
            audioBuffers[i] = nullptr;
        }
        audioSamples[i] = 0;
    }
    for (int i = 0; i < BGM_COUNT; i++) {
        if (bgmBuffers[i]) {
            linearFree(bgmBuffers[i]);
            bgmBuffers[i] = nullptr;
        }
        bgmSamples[i] = 0;
    }
    ndspExit();
    initialized = false;
}

void SoundManager::setAudioMode(int mode) {
    audioMode = mode % 3;
    if (audioMode < 0) audioMode = 0;
    if (audioMode != 0) {
        stopMusic();
    }
}