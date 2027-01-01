#include "SoundManager.hpp"
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace {
    // Soft limiter to maximize the volume on the 3DS speakers without clipping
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

    // Channels 0–4: Loud sound effects for the 3DS speakers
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

    // Channels 5 & 6: Background music channels (Main continuous loop + Special Triple/Frenzy loop)
    int bgmChannels[2] = { BGM_MAIN_CHANNEL, BGM_ALT_CHANNEL };
    float bgmMix[12] = {0};
    bgmMix[0] = 0.85f;
    bgmMix[1] = 0.85f;
    for (int i = 0; i < 2; i++) {
        int ch = bgmChannels[i];
        ndspChnReset(ch);
        ndspChnSetInterp(ch, NDSP_INTERP_LINEAR);
        ndspChnSetRate(ch, 11025.0f);
        ndspChnSetFormat(ch, NDSP_FORMAT_MONO_PCM16);
        ndspChnSetMix(ch, bgmMix);
    }

    generateSamples(SFX_SHOOT,       22050, 0.08f);
    generateSamples(SFX_MUSHROOM,    22050, 0.05f);
    generateSamples(SFX_ENEMY_HIT,   22050, 0.14f);
    generateSamples(SFX_POWERUP,     22050, 0.24f);
    generateSamples(SFX_PLAYER_HIT,  22050, 0.42f);
    generateSamples(SFX_LEVEL_UP,    22050, 0.36f);
    generateSamples(SFX_FLEA,        22050, 0.34f);
    generateSamples(SFX_SCORPION,    22050, 0.38f);
    generateSamples(SFX_SPIDER,      22050, 0.28f);
    generateSamples(SFX_STEP,        22050, 0.045f);
    generateSamples(SFX_ACHIEVEMENT, 22050, 0.55f);

    initialized = true;
}

void SoundManager::stepMusicPreload() {
    if (!initialized || audioMode != 0) return;
    for (int t = 0; t < BGM_COUNT; ++t) {
        if (!bgmBuffers[t]) {
            generateMusic(static_cast<MusicTrack>(t), 11025);
            return; // Generates only 1 track per frame (~30ms), keeping UI at 60 FPS
        }
    }
}

void SoundManager::ensureMusicLoaded() {
    if (!initialized || audioMode != 0) return;
    for (int t = 0; t < BGM_COUNT; ++t) {
        if (!bgmBuffers[t]) {
            generateMusic(static_cast<MusicTrack>(t), 11025);
        }
    }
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
            float freq = 110.0f - 40.0f * t; // Slightly more noticeable on the 3DS's small speakers
            phase += freq / sampleRate;
            float bass = 4.0f * std::fabs(std::fmod(phase, 1.0f) - 0.5f) - 1.0f;
            sample = bass * 0.60f * env;
        }
        else if (sfx == SFX_ACHIEVEMENT) {
            // Distinct 5-note bright fanfare (G5 -> D6 -> B5 -> D6 -> G6 sparkle)
            float freq = 783.99f;
            if (t >= 0.56f)      freq = 1567.98f + 45.0f * std::sin(t * 95.0f * 6.28318f); // Shimmering G6
            else if (t >= 0.42f) freq = 1174.66f; // D6
            else if (t >= 0.28f) freq = 987.77f;  // B5
            else if (t >= 0.14f) freq = 1174.66f; // D6
            else                 freq = 783.99f;  // G5

            phase += freq / sampleRate;
            float noteEnv = (t >= 0.56f) ? (1.0f - (t - 0.56f) / 0.44f) : 0.90f;
            float sq = (std::fmod(phase, 1.0f) < 0.30f ? 0.55f : -0.55f);
            float tri = 4.0f * std::fabs(std::fmod(phase * 0.5f, 1.0f) - 0.5f) - 1.0f;
            sample = (sq * 0.65f + tri * 0.35f) * noteEnv;
        }

        buf[i] = toBoostedPCM16(sample, 1.55f);
    }

    DSP_FlushDataCache(buf, bufferSize);

    audioBuffers[sfx] = buf;
    audioSamples[sfx] = numSamples;
}

void SoundManager::generateMusic(MusicTrack track, int sampleRate) {
    // 128-step (~22.4s Normal / ~17.3s Frenzy) true arcade loop:
    // Part A (Steps 0..63): Iconic opening theme established for ~11s
    // Part B (Steps 64..95): Energetic mid-song lift / bridge
    // Part A' (Steps 96..127): Return to the main motif with a driving turnaround

    const float normalLead[128] = {
        // --- PART A: Original Theme (2 full statements, ~11 seconds) ---
        220.00f, 329.63f, 261.63f, 329.63f, 293.66f, 349.23f, 329.63f, 261.63f,
        220.00f, 329.63f, 392.00f, 329.63f, 293.66f, 261.63f, 246.94f, 196.00f,

        220.00f, 329.63f, 261.63f, 329.63f, 293.66f, 349.23f, 329.63f, 261.63f,
        220.00f, 329.63f, 392.00f, 440.00f, 392.00f, 329.63f, 293.66f, 246.94f,

        220.00f, 329.63f, 261.63f, 329.63f, 293.66f, 349.23f, 329.63f, 261.63f,
        220.00f, 329.63f, 392.00f, 329.63f, 293.66f, 261.63f, 246.94f, 196.00f,

        220.00f, 329.63f, 261.63f, 329.63f, 293.66f, 349.23f, 392.00f, 440.00f,
        493.88f, 440.00f, 392.00f, 329.63f, 293.66f, 261.63f, 246.94f, 220.00f,

        // --- PART B: Melodic Bridge (Higher energy, ~5.6 seconds) ---
        349.23f, 440.00f, 523.25f, 440.00f, 392.00f, 493.88f, 587.33f, 493.88f,
        523.25f, 659.25f, 587.33f, 523.25f, 493.88f, 440.00f, 392.00f, 329.63f,

        349.23f, 440.00f, 523.25f, 587.33f, 659.25f, 587.33f, 523.25f, 440.00f,
        493.88f, 587.33f, 523.25f, 493.88f, 440.00f, 392.00f, 329.63f, 246.94f,

        // --- PART A': Return to Main Theme (~5.6 seconds) ---
        220.00f, 329.63f, 261.63f, 329.63f, 293.66f, 349.23f, 329.63f, 261.63f,
        220.00f, 329.63f, 392.00f, 329.63f, 293.66f, 261.63f, 246.94f, 196.00f,

        220.00f, 329.63f, 392.00f, 440.00f, 523.25f, 440.00f, 392.00f, 329.63f,
        293.66f, 349.23f, 329.63f, 261.63f, 246.94f, 220.00f, 246.94f, 196.00f
    };

    const float frenzyLead[128] = {
        // --- PART A: Original Frenzy Rush (established for ~8.6 seconds) ---
        220.00f, 440.00f, 233.08f, 466.16f, 261.63f, 523.25f, 293.66f, 311.13f,
        329.63f, 659.25f, 311.13f, 293.66f, 261.63f, 246.94f, 220.00f, 196.00f,

        220.00f, 440.00f, 233.08f, 466.16f, 261.63f, 523.25f, 293.66f, 311.13f,
        329.63f, 659.25f, 587.33f, 523.25f, 493.88f, 440.00f, 392.00f, 329.63f,

        220.00f, 440.00f, 233.08f, 466.16f, 261.63f, 523.25f, 293.66f, 311.13f,
        329.63f, 659.25f, 311.13f, 293.66f, 261.63f, 246.94f, 220.00f, 196.00f,

        220.00f, 440.00f, 246.94f, 493.88f, 261.63f, 523.25f, 311.13f, 622.25f,
        329.63f, 659.25f, 587.33f, 523.25f, 466.16f, 440.00f, 392.00f, 329.63f,

        // --- PART B: High-Tension Escalation (~4.3 seconds) ---
        293.66f, 587.33f, 329.63f, 659.25f, 349.23f, 698.46f, 392.00f, 783.99f,
        440.00f, 880.00f, 783.99f, 698.46f, 659.25f, 587.33f, 523.25f, 493.88f,

        440.00f, 659.25f, 587.33f, 523.25f, 493.88f, 587.33f, 523.25f, 466.16f,
        440.00f, 523.25f, 493.88f, 440.00f, 392.00f, 349.23f, 329.63f, 246.94f,

        // --- PART A': Return to Frenzy Motif (~4.3 seconds) ---
        220.00f, 440.00f, 233.08f, 466.16f, 261.63f, 523.25f, 293.66f, 311.13f,
        329.63f, 659.25f, 311.13f, 293.66f, 261.63f, 246.94f, 220.00f, 196.00f,

        220.00f, 440.00f, 261.63f, 523.25f, 329.63f, 659.25f, 440.00f, 880.00f,
        659.25f, 587.33f, 523.25f, 440.00f, 329.63f, 261.63f, 246.94f, 196.00f
    };

    const float tripleLead[128] = {
     // --- PART A: Heroic Triple-Wave March ---
     293.66f, 440.00f, 349.23f, 440.00f, 392.00f, 523.25f, 440.00f, 349.23f,
     293.66f, 440.00f, 587.33f, 523.25f, 440.00f, 392.00f, 349.23f, 329.63f,

     293.66f, 440.00f, 349.23f, 523.25f, 587.33f, 659.25f, 587.33f, 440.00f,
     392.00f, 493.88f, 587.33f, 523.25f, 440.00f, 392.00f, 349.23f, 261.63f,

     293.66f, 440.00f, 349.23f, 440.00f, 392.00f, 523.25f, 440.00f, 349.23f,
     293.66f, 440.00f, 587.33f, 659.25f, 698.46f, 659.25f, 587.33f, 440.00f,

     392.00f, 587.33f, 523.25f, 440.00f, 349.23f, 523.25f, 440.00f, 329.63f,
     293.66f, 349.23f, 392.00f, 440.00f, 523.25f, 440.00f, 349.23f, 261.63f,

     // --- PART B: Soaring Arcade Bridge ---
     466.16f, 587.33f, 698.46f, 587.33f, 523.25f, 659.25f, 783.99f, 659.25f,
     587.33f, 698.46f, 880.00f, 783.99f, 698.46f, 659.25f, 587.33f, 523.25f,

     466.16f, 587.33f, 698.46f, 783.99f, 880.00f, 783.99f, 698.46f, 587.33f,
     523.25f, 659.25f, 587.33f, 523.25f, 440.00f, 392.00f, 349.23f, 329.63f,

     // --- PART A': Triumphant Return ---
     293.66f, 440.00f, 349.23f, 440.00f, 392.00f, 523.25f, 440.00f, 349.23f,
     293.66f, 440.00f, 587.33f, 523.25f, 440.00f, 392.00f, 349.23f, 329.63f,

     293.66f, 440.00f, 523.25f, 587.33f, 698.46f, 659.25f, 587.33f, 523.25f,
     440.00f, 523.25f, 440.00f, 392.00f, 349.23f, 329.63f, 293.66f, 261.63f
    };

    // Independent root bass notes every 4 steps for a real multi-channel arcade groove
    const float normalBassRoots[32] = {
        110.00f, 110.00f, 130.81f, 98.00f,  // Part A (1)
        110.00f, 110.00f, 146.83f, 123.47f, // Part A (2)
        110.00f, 110.00f, 130.81f, 98.00f,  // Part A (3)
        110.00f, 146.83f, 164.81f, 110.00f, // Part A (4)
        174.61f, 196.00f, 130.81f, 164.81f, // Part B Bridge (1)
        174.61f, 146.83f, 164.81f, 123.47f, // Part B Bridge (2)
        110.00f, 110.00f, 130.81f, 98.00f,  // Part A' Return (1)
        110.00f, 130.81f, 146.83f, 98.00f   // Part A' Return (2)
    };

    const float frenzyBassRoots[32] = {
        110.00f, 116.54f, 130.81f, 146.83f,
        164.81f, 146.83f, 130.81f, 110.00f,
        110.00f, 116.54f, 130.81f, 146.83f,
        164.81f, 174.61f, 164.81f, 123.47f,
        146.83f, 164.81f, 174.61f, 196.00f,
        220.00f, 196.00f, 174.61f, 164.81f,
        110.00f, 116.54f, 130.81f, 146.83f,
        164.81f, 130.81f, 123.47f, 98.00f
    };

    const float tripleBassRoots[32] = {
     146.83f, 146.83f, 174.61f, 130.81f,
     146.83f, 146.83f, 196.00f, 130.81f,
     146.83f, 146.83f, 174.61f, 220.00f,
     196.00f, 174.61f, 146.83f, 130.81f,
     116.54f, 130.81f, 146.83f, 174.61f,
     116.54f, 130.81f, 110.00f, 130.81f,
     146.83f, 146.83f, 174.61f, 130.81f,
     146.83f, 174.61f, 110.00f, 130.81f
    };

    constexpr int NUM_STEPS = 128;
     float stepDuration = (track == BGM_FRENZY) ? 0.135f
                    : (track == BGM_TRIPLE) ? 0.152f
                                            : 0.175f;
    int samplesPerStep = static_cast<int>(sampleRate * stepDuration);
    int totalSamples = samplesPerStep * NUM_STEPS;
    size_t bufferSize = totalSamples * sizeof(s16);

    s16* buf = static_cast<s16*>(linearAlloc(bufferSize));
    if (!buf) return;

    float phase = 0.0f;
    float bassPhase = 0.0f;
     const float* notes = (track == BGM_FRENZY) ? frenzyLead
                    : (track == BGM_TRIPLE) ? tripleLead
                                            : normalLead;
    const float* roots = (track == BGM_FRENZY) ? frenzyBassRoots
                    : (track == BGM_TRIPLE) ? tripleBassRoots
                                            : normalBassRoots;

    for (int step = 0; step < NUM_STEPS; step++) {
        float freq = notes[step];
        // Pumping octave bassline (root on even steps, octave on odd steps)
        float root = roots[step / 4];
        float bassFreq = (step % 2 == 0) ? root : (root * 2.0f);

                float phaseInc = freq / static_cast<float>(sampleRate);
        float bassInc  = bassFreq / static_cast<float>(sampleRate);
        float invSteps = 1.0f / static_cast<float>(samplesPerStep);
        int hatSamples = (step % 2 == 1) ? static_cast<int>(samplesPerStep * 0.14f) : 0;
        u32 lcg = 0x12345678u + static_cast<u32>(step * 1013);

        for (int s = 0; s < samplesPerStep; s++) {
            float st = static_cast<float>(s) * invSteps;

            float env = 1.0f;
            if (st < 0.04f) {
                env = st * 25.0f;
            } else if (st > 0.78f) {
                env = (1.0f - st) * 4.54545f;
            }

            phase += phaseInc;
            if (phase >= 1.0f) phase -= 1.0f;

            bassPhase += bassInc;
            if (bassPhase >= 1.0f) bassPhase -= 1.0f;

            float lead = (phase < 0.25f) ? 0.62f : -0.62f;
            float bpDiff = bassPhase - 0.5f;
            float bass = 4.0f * (bpDiff < 0.0f ? -bpDiff : bpDiff) - 1.0f;

            float perc = 0.0f;
            if (s < hatSamples) {
                float pEnv = 1.0f - (static_cast<float>(s) / static_cast<float>(hatSamples));
                lcg = lcg * 1664525u + 1013904223u;
                float n = (static_cast<float>(lcg >> 16) / 32768.0f) - 1.0f;
                perc = n * 0.14f * pEnv;
            }

            float sample = (lead * 0.54f + bass * 0.42f) * env + perc;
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
    if (track < 0 || track >= BGM_COUNT) {
        stopMusic();
        return;
    }
    if (!bgmBuffers[track]) {
        generateMusic(track, 11025);
    }

    musicPaused = false;

    if (track == BGM_NORMAL) {
        ndspChnSetPaused(BGM_ALT_CHANNEL, true);
        if (!mainTrackStarted) {
            ndspChnWaveBufClear(BGM_MAIN_CHANNEL);
            std::memset(&bgmWaveBufs[BGM_NORMAL], 0, sizeof(ndspWaveBuf));
            bgmWaveBufs[BGM_NORMAL].data_vaddr = bgmBuffers[BGM_NORMAL];
            bgmWaveBufs[BGM_NORMAL].nsamples = bgmSamples[BGM_NORMAL];
            bgmWaveBufs[BGM_NORMAL].looping = true;
            bgmWaveBufs[BGM_NORMAL].status = NDSP_WBUF_FREE;
            ndspChnWaveBufAdd(BGM_MAIN_CHANNEL, &bgmWaveBufs[BGM_NORMAL]);
            mainTrackStarted = true;
        }
        ndspChnSetPaused(BGM_MAIN_CHANNEL, false);
        currentTrack = BGM_NORMAL;
        return;
    }

    // Special tracks (BGM_TRIPLE / BGM_FRENZY): pause main track so it resumes later where it left off
    ndspChnSetPaused(BGM_MAIN_CHANNEL, true);
    if (track == currentTrack) {
        ndspChnSetPaused(BGM_ALT_CHANNEL, false);
        return;
    }

    ndspChnWaveBufClear(BGM_ALT_CHANNEL);
    ndspChnReset(BGM_ALT_CHANNEL);
    ndspChnSetInterp(BGM_ALT_CHANNEL, NDSP_INTERP_LINEAR);
    ndspChnSetRate(BGM_ALT_CHANNEL, 11025.0f);
    ndspChnSetFormat(BGM_ALT_CHANNEL, NDSP_FORMAT_MONO_PCM16);
    float bgmMix[12] = {0};
    bgmMix[0] = 0.85f;
    bgmMix[1] = 0.85f;
    ndspChnSetMix(BGM_ALT_CHANNEL, bgmMix);

    std::memset(&bgmWaveBufs[track], 0, sizeof(ndspWaveBuf));
    bgmWaveBufs[track].data_vaddr = bgmBuffers[track];
    bgmWaveBufs[track].nsamples = bgmSamples[track];
    bgmWaveBufs[track].looping = true;
    bgmWaveBufs[track].status = NDSP_WBUF_FREE;

    ndspChnWaveBufAdd(BGM_ALT_CHANNEL, &bgmWaveBufs[track]);
    ndspChnSetPaused(BGM_ALT_CHANNEL, false);
    currentTrack = track;
}

void SoundManager::pauseMusic(bool paused) {
    if (!initialized || currentTrack == BGM_NONE) return;
    musicPaused = paused;
    if (paused) {
        ndspChnSetPaused(BGM_MAIN_CHANNEL, true);
        ndspChnSetPaused(BGM_ALT_CHANNEL, true);
    } else {
        setMusic(currentTrack);
    }
}

void SoundManager::stopMusic() {
    if (!initialized) return;
    int bgmChannels[2] = { BGM_MAIN_CHANNEL, BGM_ALT_CHANNEL };
    float bgmMix[12] = {0};
    bgmMix[0] = 0.85f;
    bgmMix[1] = 0.85f;

    for (int i = 0; i < 2; i++) {
        int ch = bgmChannels[i];
        ndspChnSetPaused(ch, false);
        ndspChnWaveBufClear(ch);
        ndspChnReset(ch);
        ndspChnSetInterp(ch, NDSP_INTERP_LINEAR);
        ndspChnSetRate(ch, 11025.0f);
        ndspChnSetFormat(ch, NDSP_FORMAT_MONO_PCM16);
        ndspChnSetMix(ch, bgmMix);
    }

    mainTrackStarted = false;
    musicPaused = false;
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
    musicGenerated = false;
}

void SoundManager::setAudioMode(int mode) {
    audioMode = mode % 3;
    if (audioMode < 0) audioMode = 0;
    if (audioMode != 0) {
        stopMusic();
    }
}