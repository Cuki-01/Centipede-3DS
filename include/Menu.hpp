#pragma once
#include <3ds.h>
#include <citro2d.h>
#include "SaveData.hpp"
#include "SoundManager.hpp"

class Menu {
public:
    void reset();
    int getActiveTab() const { return activeTab; } // 0 = GAME, 1 = STATS, 2 = INFO
    void update(u32 kDown, bool screenTapped, touchPosition tapPos, bool isPaused, bool& resetStatsRequested, SoundManager& sound);
    void renderTabBar(C2D_TextBuf buf);
    void renderSubTabContent(C2D_TextBuf buf, C2D_SpriteSheet sheet, int animTimer, const SaveData& stats);

private:
    int activeTab = 0;            // 0 = GAME, 1 = STATS, 2 = INFO
    int infoEnemyIdx = 0;         // 0 = Centipede, 1 = Spider, 2 = Flea, 3 = Scorpion, 4 = Power-Up
    bool infoCardFocused = false; // true quando sei dentro la card dei nemici
    int resetConfirmTimer = 0;    // Timer conferma reset statistiche (180 frame = 3 sec)
    int resetDoneTimer = 0;       // Messaggio feedback dopo l'azzeramento

    void drawText(C2D_TextBuf buf, const char* str, float x, float y, float scale, u32 color, bool center = false, bool rightAlign = false);
};