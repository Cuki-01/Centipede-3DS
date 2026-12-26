#pragma once
#include <3ds.h>

struct SaveData {
    u32 magic = 0x43454E54; // "CENT"
    u32 version = 2;
    int highScore = 0;
    int maxLevel = 1;
    int gamesPlayed = 0;
    int centipedesKilled = 0;
    int spidersKilled = 0;
    int fleasKilled = 0;
    int scorpionsKilled = 0;
    int mushroomsDestroyed = 0;
    int powerUpsCollected = 0;
    int audioMode = 0; // 0 = ALL (Musica + SFX), 1 = SFX ONLY, 2 = MUTED
};