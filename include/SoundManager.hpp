#pragma once
#include <3ds.h>

enum SoundEffect {
    SFX_SHOOT = 0,
    SFX_MUSHROOM,
    SFX_ENEMY_HIT,
    SFX_POWERUP,
    SFX_PLAYER_HIT,
    SFX_LEVEL_UP,
    SFX_FLEA,
    SFX_SCORPION,
    SFX_SPIDER,
    SFX_STEP,
    SFX_COUNT
};

enum MusicTrack {
    BGM_NONE = -1,
    BGM_NORMAL = 0,
    BGM_FRENZY,
    BGM_COUNT
};

class SoundManager {
public:
    void init();
    void setAudioMode(int mode); // 0 = ALL, 1 = SFX ONLY, 2 = MUTED
    int getAudioMode() const { return audioMode; }
    void play(SoundEffect sfx);
    void setMusic(MusicTrack track);
    void stopMusic();
    void cleanup();

private:
    static constexpr int SFX_CHANNELS = 5; // Canali 0..4 per gli effetti
    static constexpr int BGM_CHANNEL  = 5; // Canale 5 riservato alla musica in loop

    bool initialized = false;
    int audioMode = 0;
    ndspWaveBuf channelBufs[SFX_CHANNELS] = {};
    s16* audioBuffers[SFX_COUNT] = {};
    int audioSamples[SFX_COUNT] = {};
    int nextChannel = 0;

    ndspWaveBuf bgmWaveBuf = {};
    s16* bgmBuffers[BGM_COUNT] = {};
    int bgmSamples[BGM_COUNT] = {};
    MusicTrack currentTrack = BGM_NONE;

    void generateSamples(SoundEffect sfx, int sampleRate, float durationSec);
    void generateMusic(MusicTrack track, int sampleRate);
};