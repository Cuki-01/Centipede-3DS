#pragma once
#include <3ds.h>

struct SaveData {
    u32 magic = 0x43454E54;
    u32 version = 3;
    int highScore = 0;
    int maxLevel = 1;
    int gamesPlayed = 0;
    int centipedesKilled = 0;
    int spidersKilled = 0;
    int fleasKilled = 0;
    int scorpionsKilled = 0;
    int mushroomsDestroyed = 0;
    int powerUpsCollected = 0;
    int audioMode = 0; // 0 = ALL (Music + SFX), 1 = SFX ONLY, 2 = MUTED
    char playerName[11] = "PLAYER"; // Max 10 chars + '\0'
    char consoleId[25] = "";        // Unique random ID generated on first boot
};