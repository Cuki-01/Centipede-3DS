#include "Menu.hpp"
#include "sprites.h"
#include <cstdio>
#include "ArcadeFont.hpp"
#include "Config.hpp"

void Menu::reset() {
    activeTab = 0;
    infoEnemyIdx = 0;
    infoCardFocused = false;
    resetConfirmTimer = 0;
    resetDoneTimer = 0;
}

void Menu::drawText(C2D_TextBuf buf, const char* str, float x, float y, float scale, u32 color, bool center, bool rightAlign) {
    (void)buf;
    float arcadeScale = 1.0f;
    if (scale >= 0.80f)      arcadeScale = 1.75f; // < e >
    else if (scale >= 0.54f) arcadeScale = 1.25f; //Headings and Large Numbers
    else                     arcadeScale = 1.0f;  // Native 8x8 (maximum readability)

    ArcadeFont::drawText(str, x, y, arcadeScale, color, center, rightAlign, 0.50f);
}

void Menu::update(u32 kDown, bool screenTapped, touchPosition tapPos, bool isPaused, bool& resetStatsRequested, SoundManager& sound) {
    resetStatsRequested = false;
    if (resetConfirmTimer > 0) resetConfirmTimer--;
    if (resetDoneTimer > 0) resetDoneTimer--;

    bool canNavigateTabs = (activeTab != 0) || isPaused;

    // 1. L / R shoulder buttons:
    if (!canNavigateTabs) {
        if (kDown & KEY_L) {
            activeTab = 1;
            infoCardFocused = false;
            resetConfirmTimer = 0;
            sound.play(SFX_MUSHROOM);
        }
    } else {
        if (activeTab == 2 && infoCardFocused) {
            if (kDown & KEY_L) {
                infoEnemyIdx = (infoEnemyIdx + 5) % 6;
                sound.play(SFX_MUSHROOM);
            } else if (kDown & KEY_R) {
                infoEnemyIdx = (infoEnemyIdx + 1) % 6;
                sound.play(SFX_MUSHROOM);
            }
        } else {
            if (kDown & KEY_L) {
                activeTab = (activeTab + 2) % 3;
                infoCardFocused = false;
                resetConfirmTimer = 0;
                sound.play(SFX_MUSHROOM);
            } else if (kDown & KEY_R) {
                activeTab = (activeTab + 1) % 3;
                infoCardFocused = false;
                resetConfirmTimer = 0;
                sound.play(SFX_MUSHROOM);
            }
        }
    }

    // 2. Switch tabs using the touch controls on the top bar (y: 4..30)
    if (screenTapped && tapPos.py >= 4 && tapPos.py <= 30) {
        int newTab = activeTab;
        if (tapPos.px >= 10 && tapPos.px < 110) newTab = 0;
        else if (tapPos.px >= 110 && tapPos.px < 210) newTab = 1;
        else if (tapPos.px >= 210 && tapPos.px <= 310) newTab = 2;

        if (newTab != activeTab) {
            activeTab = newTab;
            infoCardFocused = false;
            resetConfirmTimer = 0;
            sound.play(SFX_MUSHROOM);
        }
    }

    // 3. RESET STATS button on the STATS tab (y: 194..216, or the Y key)
    if (activeTab == 1) {
        bool tapReset = screenTapped && (tapPos.px >= 70 && tapPos.px <= 250 && tapPos.py >= 194 && tapPos.py <= 216);
        if (tapReset || (kDown & KEY_Y)) {
            if (resetConfirmTimer > 0) {
                resetConfirmTimer = 0;
                resetDoneTimer = 90;
                resetStatsRequested = true;
                sound.play(SFX_PLAYER_HIT);
            } else {
                resetConfirmTimer = 180;
                sound.play(SFX_MUSHROOM);
            }
        }
    }

    // 4. D-Pad Navigation (active during Pause or when you're in STATS / INFO)
    if (canNavigateTabs) {
        if (activeTab == 2 && infoCardFocused) {
            if (kDown & KEY_LEFT) {
                infoEnemyIdx = (infoEnemyIdx + 5) % 6;
                sound.play(SFX_MUSHROOM);
            } else if (kDown & KEY_RIGHT) {
                infoEnemyIdx = (infoEnemyIdx + 1) % 6;
                sound.play(SFX_MUSHROOM);
            } else if (kDown & KEY_UP) {
                infoCardFocused = false;
                sound.play(SFX_MUSHROOM);
            }
        } else {
            if (kDown & KEY_RIGHT) {
                activeTab = (activeTab + 1) % 3;
                infoCardFocused = false;
                resetConfirmTimer = 0;
                sound.play(SFX_MUSHROOM);
            } else if (kDown & KEY_LEFT) {
                activeTab = (activeTab + 2) % 3;
                infoCardFocused = false;
                resetConfirmTimer = 0;
                sound.play(SFX_MUSHROOM);
            } else if (activeTab == 2 && (kDown & KEY_DOWN)) {
                infoCardFocused = true;
                sound.play(SFX_MUSHROOM);
            }
        }
    }

    // 5. < and > touch arrows on the INFO tab (y: 90..155)
    if (activeTab == 2 && screenTapped) {
        bool tapPrev = (tapPos.px >= 12 && tapPos.px <= 68 && tapPos.py >= 90 && tapPos.py <= 155);
        bool tapNext = (tapPos.px >= 252 && tapPos.px <= 308 && tapPos.py >= 90 && tapPos.py <= 155);
        if (tapPrev) {
            infoCardFocused = true;
            infoEnemyIdx = (infoEnemyIdx + 5) % 6;
            sound.play(SFX_MUSHROOM);
        } else if (tapNext) {
            infoCardFocused = true;
            infoEnemyIdx = (infoEnemyIdx + 1) % 6;
            sound.play(SFX_MUSHROOM);
        }
    }
}

void Menu::renderTabBar(C2D_TextBuf buf) {
    u32 yellow = C2D_Color32(255, 232, 0, 255);
    u32 green  = C2D_Color32(50, 230, 80, 255);
    u32 gray   = C2D_Color32(150, 155, 175, 255);
    u32 cardBg = C2D_Color32(24, 28, 44, 255);

    const char* tabNames[3] = {"GAME", "STATS", "INFO"};
    for (int t = 0; t < 3; t++) {
        float tx = 12.0f + t * 100.0f;
        bool selected = (activeTab == t);
        bool barFocused = selected && !infoCardFocused;
        u32 bgCol  = barFocused ? C2D_Color32(38, 52, 82, 255) : cardBg;
        u32 txtCol = selected ? yellow : gray;
        C2D_DrawRectSolid(tx, 6.0f, 0.1f, 96.0f, 22.0f, bgCol);
        if (barFocused) {
            C2D_DrawRectSolid(tx, 26.0f, 0.2f, 96.0f, 2.0f, green);
        }
        drawText(buf, tabNames[t], tx + 48.0f, 10.0f, 0.46f, txtCol, true);
    }
}

void Menu::renderSubTabContent(C2D_TextBuf buf, C2D_SpriteSheet sheet, int animTimer, const SaveData& stats) {
    u32 white  = C2D_Color32(255, 255, 255, 255);
    u32 yellow = C2D_Color32(255, 232, 0, 255);
    u32 green  = C2D_Color32(50, 230, 80, 255);
    u32 cyan   = C2D_Color32(70, 220, 255, 255);
    u32 orange = C2D_Color32(255, 110, 40, 255);
    u32 gray   = C2D_Color32(150, 155, 175, 255);
    u32 cardBg = C2D_Color32(24, 28, 44, 255);

    char bufStr[64];

    if (activeTab == 1) {
        // --- TAB 1: STATISTICS ---
        C2D_DrawRectSolid(12.0f, 34.0f, 0.1f, 144.0f, 42.0f, cardBg);
        drawText(buf, "GAMES PLAYED", 84.0f, 39.0f, 0.40f, cyan, true);
        std::snprintf(bufStr, sizeof(bufStr), "%d", stats.gamesPlayed);
        drawText(buf, bufStr, 84.0f, 55.0f, 0.62f, white, true);

        C2D_DrawRectSolid(164.0f, 34.0f, 0.1f, 144.0f, 42.0f, cardBg);
        drawText(buf, "BEST WAVE", 236.0f, 39.0f, 0.40f, yellow, true);
        std::snprintf(bufStr, sizeof(bufStr), "LVL %d", stats.maxLevel);
        drawText(buf, bufStr, 236.0f, 55.0f, 0.62f, yellow, true);

        C2D_DrawRectSolid(12.0f, 82.0f, 0.1f, 296.0f, 70.0f, cardBg);
        drawText(buf, "ENEMIES DEFEATED", 160.0f, 86.0f, 0.44f, green, true);

        std::snprintf(bufStr, sizeof(bufStr), "CENTIPEDES: %d", stats.centipedesKilled);
        drawText(buf, bufStr, 24.0f, 105.0f, 0.45f, white);

        std::snprintf(bufStr, sizeof(bufStr), "SPIDERS: %d", stats.spidersKilled);
        drawText(buf, bufStr, 180.0f, 105.0f, 0.45f, white);

        std::snprintf(bufStr, sizeof(bufStr), "FLEAS: %d", stats.fleasKilled);
        drawText(buf, bufStr, 24.0f, 128.0f, 0.45f, white);

        std::snprintf(bufStr, sizeof(bufStr), "SCORPIONS: %d", stats.scorpionsKilled);
        drawText(buf, bufStr, 180.0f, 128.0f, 0.45f, white);

        C2D_DrawRectSolid(12.0f, 158.0f, 0.1f, 144.0f, 30.0f, cardBg);
        std::snprintf(bufStr, sizeof(bufStr), "MUSHROOMS: %d", stats.mushroomsDestroyed);
        drawText(buf, bufStr, 84.0f, 166.0f, 0.42f, orange, true);

        C2D_DrawRectSolid(164.0f, 158.0f, 0.1f, 144.0f, 30.0f, cardBg);
        std::snprintf(bufStr, sizeof(bufStr), "POWER-UPS: %d", stats.powerUpsCollected);
        drawText(buf, bufStr, 236.0f, 166.0f, 0.42f, cyan, true);

         // RESET STATS button with a 2-step confirmation
        u32 btnBg  = (resetConfirmTimer > 0) ? C2D_Color32(140, 30, 30, 255) : C2D_Color32(45, 25, 32, 255);
        u32 btnTxt = (resetConfirmTimer > 0) ? yellow : C2D_Color32(255, 85, 85, 255);
        C2D_DrawRectSolid(70.0f, 194.0f, 0.1f, 180.0f, 20.0f, btnBg);

        if (resetDoneTimer > 0) {
            drawText(buf, "STATS CLEARED!", 160.0f, 197.0f, 0.42f, green, true);
        } else if (resetConfirmTimer > 0) {
            drawText(buf, "TAP AGAIN / Y TO CONFIRM", 160.0f, 197.0f, 0.40f, btnTxt, true);
        } else {
            drawText(buf, "RESET STATS (TAP / Y)", 160.0f, 197.0f, 0.42f, btnTxt, true);
        }

        drawText(buf, "PAUSED - SELECT GAME TAB TO RESUME", 160.0f, 220.0f, 0.38f, gray, true);
        } else if (activeTab == 2) {
        // --- TAB 2: ENEMY INFO (Name at the top -> Sprite in the center -> Description at the bottom) ---
       const char* names[6] = {
            "CENTIPEDE (100-10 PTS)",
            "SPIDER (300-900 PTS)",
            "FLEA (200 PTS - 2 HITS)",
            "SCORPION (1000 PTS)",
            "SPECIAL POWER-UPS",
            "BONUS STAGE (EVERY 4 WAVES)"
        };
        /// Maximum of 32 characters per line: no overflow and crisp 1:1 font
        const char* desc1[6] = {
            "WINDS THROUGH MUSHROOMS",
            "BOUNCES IN PLAYER ZONE",
            "SPAWNS AT LVL 2+ WHEN",
            "SPAWNS AT LVL 4+ AND",
            "DOUBLE LASER: TWIN FIRE",
            "20S RUSH EVERY 4TH WAVE"  
        };
        const char* desc2[6] = {
            "& SPLITS WHEN SHOT.",
            "AND EATS MUSHROOMS.",
            "MUSHROOMS ARE LOW.",
            "POISONS MUSHROOMS.",
            "BLUE SHIELD: BLOCKS",
            "NO LIFE LOSS!",       
        };
        const char* desc3[6] = {
            "3X PTS IN FRENZY WAVES!",
            "CLOSER = MORE POINTS!",
            "SPEEDS UP ON FIRST HIT.",
            "POISONED ONES MAKE CENTIPEDE DIVE!",
            "BLUE SHIELD: BLOCKS ONE ENEMY HIT",
            "DOUBLE LASER + BONUS!"   
        };

        u32 infoBg = infoCardFocused ? C2D_Color32(30, 38, 60, 255) : cardBg;
        C2D_DrawRectSolid(12.0f, 34.0f, 0.1f, 296.0f, 174.0f, infoBg);

        // Green border on the card when the D-Pad focus is on INFO
        if (infoCardFocused) {
            C2D_DrawRectSolid(12.0f, 34.0f, 0.2f, 296.0f, 2.0f, green);
            C2D_DrawRectSolid(12.0f, 206.0f, 0.2f, 296.0f, 2.0f, green);
            C2D_DrawRectSolid(12.0f, 34.0f, 0.2f, 2.0f, 174.0f, green);
            C2D_DrawRectSolid(306.0f, 34.0f, 0.2f, 2.0f, 174.0f, green);
        }

        // Name above
        drawText(buf, names[infoEnemyIdx], 160.0f, 43.0f, 0.54f, yellow, true);

        // Side arrows < and > (yellow when the card has focus, green otherwise)
        u32 arrowCol = infoCardFocused ? yellow : green;
        drawText(buf, "<", 32.0f, 100.0f, 0.85f, arrowCol, true);
        drawText(buf, ">", 288.0f, 100.0f, 0.85f, arrowCol, true);

        // Animated sprite in the center
        if (sheet) {
            int frame = (animTimer / 8) % 2;
            if (infoEnemyIdx == 0) {
                size_t hIdx = (frame == 0) ? sprites_centipede_head_0_idx : sprites_centipede_head_1_idx;
                size_t bIdx = (frame == 0) ? sprites_centipede_body_0_idx : sprites_centipede_body_1_idx;
                for (int k = 2; k >= 1; k--) {
                    C2D_Sprite bSpr;
                    C2D_SpriteFromSheet(&bSpr, sheet, bIdx);
                    C2D_SpriteSetCenter(&bSpr, 0.5f, 0.5f);
                    C2D_SpriteSetScale(&bSpr, 1.8f, 1.8f);
                    C2D_SpriteSetPos(&bSpr, 178.0f - k * 18.0f, 108.0f);
                    C2D_SpriteSetDepth(&bSpr, 0.5f);
                    drawBrightSprite(&bSpr);
                }
                C2D_Sprite hSpr;
                C2D_SpriteFromSheet(&hSpr, sheet, hIdx);
                C2D_SpriteSetCenter(&hSpr, 0.5f, 0.5f);
                C2D_SpriteSetScale(&hSpr, 1.8f, 1.8f);
                C2D_SpriteSetPos(&hSpr, 178.0f, 108.0f);
                C2D_SpriteSetDepth(&hSpr, 0.5f);
                drawBrightSprite(&hSpr);
            } else if (infoEnemyIdx == 4) {
                C2D_Sprite dSpr, sSpr;
                C2D_SpriteFromSheet(&dSpr, sheet, sprites_doublelaser_idx);
                C2D_SpriteSetCenter(&dSpr, 0.5f, 0.5f);
                C2D_SpriteSetScale(&dSpr, 1.8f, 1.8f);
                C2D_SpriteSetPos(&dSpr, 136.0f, 108.0f);
                C2D_SpriteSetDepth(&dSpr, 0.5f);
                drawBrightSprite(&dSpr);

                C2D_SpriteFromSheet(&sSpr, sheet, sprites_shield_idx);
                C2D_SpriteSetCenter(&sSpr, 0.5f, 0.5f);
                C2D_SpriteSetScale(&sSpr, 1.8f, 1.8f);
                C2D_SpriteSetPos(&sSpr, 184.0f, 108.0f);
                C2D_SpriteSetDepth(&sSpr, 0.5f);
                drawBrightSprite(&sSpr);
            } else if (infoEnemyIdx == 5) {
                size_t fIdx = (frame == 0) ? sprites_flea_0_idx : sprites_flea_1_idx;
                size_t hIdx = (frame == 0) ? sprites_centipede_head_0_frenzy_idx : sprites_centipede_head_1_frenzy_idx;
                size_t sIdx = (frame == 0) ? sprites_spider_0_idx : sprites_spider_1_idx;

                C2D_Sprite fSpr, hSpr, sSpr;
                C2D_SpriteFromSheet(&fSpr, sheet, fIdx);
                C2D_SpriteSetCenter(&fSpr, 0.5f, 0.5f);
                C2D_SpriteSetScale(&fSpr, 1.7f, 1.7f);
                C2D_SpriteSetPos(&fSpr, 124.0f, 108.0f);
                C2D_SpriteSetDepth(&fSpr, 0.5f);
                drawBrightSprite(&fSpr);

                C2D_SpriteFromSheet(&hSpr, sheet, hIdx);
                C2D_SpriteSetCenter(&hSpr, 0.5f, 0.5f);
                C2D_SpriteSetScale(&hSpr, 1.7f, 1.7f);
                C2D_SpriteSetPos(&hSpr, 160.0f, 108.0f);
                C2D_SpriteSetDepth(&hSpr, 0.5f);
                drawBrightSprite(&hSpr);

                C2D_SpriteFromSheet(&sSpr, sheet, sIdx);
                C2D_SpriteSetCenter(&sSpr, 0.5f, 0.5f);
                C2D_SpriteSetScale(&sSpr, 1.7f, 1.7f);
                C2D_SpriteSetPos(&sSpr, 196.0f, 108.0f);
                C2D_SpriteSetDepth(&sSpr, 0.5f);
                drawBrightSprite(&sSpr);
            } else {
                size_t idx = sprites_spider_0_idx;
                if (infoEnemyIdx == 1) idx = (frame == 0) ? sprites_spider_0_idx : sprites_spider_1_idx;
                else if (infoEnemyIdx == 2) idx = (frame == 0) ? sprites_flea_0_idx : sprites_flea_1_idx;
                else if (infoEnemyIdx == 3) idx = (frame == 0) ? sprites_scorpion_0_idx : sprites_scorpion_1_idx;

                C2D_Sprite eSpr;
                C2D_SpriteFromSheet(&eSpr, sheet, idx);
                C2D_SpriteSetCenter(&eSpr, 0.5f, 0.5f);
                C2D_SpriteSetScale(&eSpr, 2.0f, 2.0f);
                C2D_SpriteSetPos(&eSpr, 160.0f, 108.0f);
                C2D_SpriteSetDepth(&eSpr, 0.5f);
                drawBrightSprite(&eSpr);
            }
        }

        // Description on 3 well-spaced lines (clear 1:1 font)
        drawText(buf, desc1[infoEnemyIdx], 160.0f, 134.0f, 0.42f, white, true);
        drawText(buf, desc2[infoEnemyIdx], 160.0f, 148.0f, 0.42f, white, true);
        drawText(buf, desc3[infoEnemyIdx], 160.0f, 164.0f, 0.40f, cyan, true);

        const char* hint = infoCardFocused ? "L/R: BROWSE  UP: TABS"
                                           : "DOWN: BROWSE ENEMIES";
        std::snprintf(bufStr, sizeof(bufStr), "CARD %d/6 - %s", infoEnemyIdx + 1, hint);
        drawText(buf, bufStr, 160.0f, 188.0f, 0.36f, gray, true);


        drawText(buf, "PAUSED - SELECT GAME TAB TO RESUME", 160.0f, 217.0f, 0.40f, yellow, true);
    }
}