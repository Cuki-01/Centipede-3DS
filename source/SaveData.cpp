#include "SaveData.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {

constexpr const char* SAVE_PATH = "sdmc:/centipede_save.dat";

constexpr AchievementInfo ACHIEVEMENTS[ACH_COUNT] = {
    { ACH_FIRST_BLOOD,     "FIRST BLOOD",     "DEFEAT YOUR FIRST FULL ENEMY" },
    { ACH_COMBO_MASTER,    "COMBO MASTER",    "CHAIN 10 KILLS AT 4X COMBO" },
    { ACH_BONUS_ACE,       "BONUS ACE",       "GET 25+ KILLS IN A BONUS STAGE" },
    { ACH_FRENZY_SURVIVOR, "FRENZY SURVIVOR", "CLEAR 5 WAVES IN FRENZY MODE" },
    { ACH_SPIDER_HUNTER,   "SPIDER HUNTER",   "KILL 5 SPIDERS AT 900 PTS RANGE" },
    { ACH_SCORPION_SLAYER, "SCORPION SLAYER", "DESTROY 15 SCORPIONS IN CAREER" },
    { ACH_UNTOUCHABLE,     "UNTOUCHABLE",     "CLEAR 3 WAVES IN A ROW UNHIT" },
    { ACH_WAVE_15,         "WAVE 15 LEGEND",  "REACH WAVE 15 IN A SINGLE RUN" },
    { ACH_ARCADE_MASTER,   "ARCADE MASTER",   "SCORE 75,000+ PTS IN ONE RUN" },
    { ACH_EXTERMINATOR,    "EXTERMINATOR",    "DEFEAT 2,500 ENEMIES IN CAREER" }
};

LightLock saveLock;
bool saveLockInit = false;
volatile bool saveThreadRunning = false;
volatile bool savePending = false;
SaveData bufferedSaveData{};

void saveThreadFunc(void*) {
    while (true) {
        LightLock_Lock(&saveLock);
        SaveData copy = bufferedSaveData;
        savePending = false;
        LightLock_Unlock(&saveLock);

        FILE* f = std::fopen(SAVE_PATH, "wb");
        if (f) {
            std::fwrite(&copy, sizeof(SaveData), 1, f);
            std::fclose(f);
        }

        LightLock_Lock(&saveLock);
        if (!savePending) {
            saveThreadRunning = false;
            LightLock_Unlock(&saveLock);
            break;
        }
        LightLock_Unlock(&saveLock);
    }
}

} // namespace

void SaveManager::load(SaveData& stats) {
    flush();
    stats = SaveData{};
    FILE* f = std::fopen(SAVE_PATH, "rb");
    if (f) {
        u32 firstWord = 0;
        if (std::fread(&firstWord, sizeof(u32), 1, f) == 1) {
            std::rewind(f);
            if (firstWord == 0x43454E54) {
                std::fread(&stats, 1, sizeof(SaveData), f);
                stats.version = 3;
                stats.playerName[10] = '\0';
                stats.consoleId[24] = '\0';
                if (stats.playerName[0] == '\0') {
                    std::strcpy(stats.playerName, "PLAYER");
                }
            } else {
                int oldHigh = 0;
                std::fread(&oldHigh, sizeof(int), 1, f);
                stats.highScore = oldHigh;
            }
        }
        std::fclose(f);
    }

    if (stats.consoleId[0] == '\0') {
        std::snprintf(stats.consoleId, sizeof(stats.consoleId), "3DS-%08X%08X",
                      static_cast<unsigned>(std::rand()),
                      static_cast<unsigned>(osGetTime() & 0xFFFFFFFF));
        save(stats, stats.highScore, stats.maxLevel);
    }
}

void SaveManager::save(SaveData& stats, int currentHighScore, int currentLevel) {
    flush();
    if (currentHighScore > stats.highScore) {
        stats.highScore = currentHighScore;
    }
    if (currentLevel > stats.maxLevel) {
        stats.maxLevel = currentLevel;
    }
    FILE* f = std::fopen(SAVE_PATH, "wb");
    if (f) {
        std::fwrite(&stats, sizeof(SaveData), 1, f);
        std::fclose(f);
    }
}

void SaveManager::saveAsync(SaveData& stats, int currentHighScore, int currentLevel) {
    if (currentHighScore > stats.highScore) {
        stats.highScore = currentHighScore;
    }
    if (currentLevel > stats.maxLevel) {
        stats.maxLevel = currentLevel;
    }

    if (!saveLockInit) {
        LightLock_Init(&saveLock);
        saveLockInit = true;
    }

    LightLock_Lock(&saveLock);
    bufferedSaveData = stats;
    savePending = true;
    if (!saveThreadRunning) {
        saveThreadRunning = true;
        LightLock_Unlock(&saveLock);

        s32 prio = 0;
        svcGetThreadPriority(&prio, CUR_THREAD_HANDLE);
        threadCreate(saveThreadFunc, nullptr, 8 * 1024, prio + 5, -2, true);
    } else {
        LightLock_Unlock(&saveLock);
    }
}

void SaveManager::flush() {
    while (saveThreadRunning) {
        svcSleepThread(5000000ULL);
    }
}

void SaveManager::resetStats(SaveData& stats, int currentHighScore) {
    char savedName[11];
    char savedId[25];
    u32 savedMedals = stats.unlockedAchievements;
    int savedAudio = stats.audioMode;

    std::memcpy(savedName, stats.playerName, sizeof(savedName));
    std::memcpy(savedId, stats.consoleId, sizeof(savedId));

    stats = SaveData{};
    stats.highScore = currentHighScore;
    stats.unlockedAchievements = savedMedals;
    stats.audioMode = savedAudio;
    std::memcpy(stats.playerName, savedName, sizeof(savedName));
    std::memcpy(stats.consoleId, savedId, sizeof(savedId));

    save(stats, currentHighScore, 1);
}

const AchievementInfo& SaveManager::getAchievementInfo(int index) {
    if (index < 0 || index >= ACH_COUNT) return ACHIEVEMENTS[0];
    return ACHIEVEMENTS[index];
}

int SaveManager::getUnlockedCount(const SaveData& stats) {
    int count = 0;
    for (int i = 0; i < ACH_COUNT; ++i) {
        if (stats.unlockedAchievements & ACHIEVEMENTS[i].flag) {
            count++;
        }
    }
    return count;
}

bool SaveManager::isUnlocked(const SaveData& stats, AchievementFlag flag) {
    return (stats.unlockedAchievements & flag) != 0;
}

bool SaveManager::unlock(SaveData& stats, AchievementFlag flag) {
    if (stats.unlockedAchievements & flag) {
        return false; // Already unlocked
    }
    stats.unlockedAchievements |= flag;
    return true;
}