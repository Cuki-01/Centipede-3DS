#pragma once
#include <3ds.h>
#include <citro2d.h>
#include "SaveData.hpp"
#include "SoundManager.hpp"
#include "LeaderboardManager.hpp"

struct MenuActions {
    bool resetStats = false;
    bool editName = false;
    bool refreshRank = false;
    bool submitRank = false;
};

class Menu {
public:
    void reset();
    int getActiveTab() const { return activeTab; } // 0 = GAME, 1 = STATS, 2 = INFO, 3 = RANK
    void update(u32 kDown, bool screenTapped, touchPosition tapPos, bool isPaused, MenuActions& actions, SoundManager& sound);
    void renderTabBar(C2D_TextBuf buf);
    void renderSubTabContent(C2D_TextBuf buf, C2D_SpriteSheet sheet, int animTimer, const SaveData& stats, LeaderboardManager& leaderboard);

private:
    int activeTab = 0;            // 0 = GAME, 1 = STATS, 2 = INFO, 3 = RANK
    int infoEnemyIdx = 0;         // 0..5
    bool infoCardFocused = false; // true when you're inside the enemies's card
    int resetConfirmTimer = 0;    // Timer for confirming statistics reset (180 frames = 3 seconds)
    int resetDoneTimer = 0;       // Feedback message after resetting
    u64 lastRankFetchMs = 0;      // Cooldown timestamp for automatic RANK tab fetches

    void drawText(C2D_TextBuf buf, const char* str, float x, float y, float scale, u32 color, bool center = false, bool rightAlign = false);
};