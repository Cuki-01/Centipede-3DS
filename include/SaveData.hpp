#pragma once
#include <3ds.h>

enum AchievementFlag : u32 {
    ACH_FIRST_BLOOD     = (1u << 0), // Defeat your first full enemy
    ACH_COMBO_MASTER    = (1u << 1), // Chain 10 kills at 4x combo
    ACH_BONUS_ACE       = (1u << 2), // Get 25+ kills in a Bonus Stage
    ACH_FRENZY_SURVIVOR = (1u << 3), // Clear 5 waves in Frenzy mode
    ACH_SPIDER_HUNTER   = (1u << 4), // Kill 5 Spiders at 900 pts range
    ACH_SCORPION_SLAYER = (1u << 5), // Destroy 15 Scorpions in career
    ACH_UNTOUCHABLE     = (1u << 6), // Clear 3 waves in a row without a hit
    ACH_WAVE_15         = (1u << 7), // Reach Wave 15 in a single run
    ACH_ARCADE_MASTER   = (1u << 8), // Score 75,000+ points in one run
    ACH_EXTERMINATOR    = (1u << 9)  // Defeat 2,500 enemies in career
};

constexpr int ACH_COUNT = 10;

struct AchievementInfo {
    AchievementFlag flag;
    const char* title;
    const char* desc;
};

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
    int audioMode = 0;             // 0 = ALL (Music + SFX), 1 = SFX ONLY, 2 = MUTED
    char playerName[11] = "PLAYER"; // Max 10 chars + '\0'
    char consoleId[25] = "";        // Unique random ID generated on first boot
    u32 unlockedAchievements = 0;   // Bitmask of AchievementFlag
    int closeSpidersKilled = 0;     // Career 900-pt Spider kills
    int frenzyWavesCleared = 0;     // Career Frenzy waves cleared
};

class SaveManager {
public:
    static void load(SaveData& stats);
    static void save(SaveData& stats, int currentHighScore, int currentLevel);
    static void saveAsync(SaveData& stats, int currentHighScore, int currentLevel);
    static void flush();
    static void resetStats(SaveData& stats, int currentHighScore);

    static const AchievementInfo& getAchievementInfo(int index);
    static int getUnlockedCount(const SaveData& stats);
    static bool isUnlocked(const SaveData& stats, AchievementFlag flag);
    static bool unlock(SaveData& stats, AchievementFlag flag);
};