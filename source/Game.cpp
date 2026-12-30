#include "Game.hpp"
#include "Config.hpp"
#include "sprites.h"
#include <cstdlib>
#include <ctime>
#include <cstdio>
#include <cstring>
#include <cmath>
#include "ArcadeFont.hpp"

void Game::init() {
    std::srand(static_cast<unsigned>(std::time(nullptr)));

    spriteSheet = C2D_SpriteSheetLoad("romfs:/gfx/sprites.t3x");
    if (!spriteSheet) {
        spriteSheet = C2D_SpriteSheetLoad("romfs:/sprites.t3x");
    }

    topTextBuf = C2D_TextBufNew(2048);
    botTextBuf = C2D_TextBufNew(1024);

    sound.init();
    leaderboard.init();

    loadHighScore();
    state = GameState::TITLE;
    titleCentipedeX = -20.0f;

    fadeAlpha = 1.0f;
    fadeDir = -1;
    pendingNewGame = false;
}

void Game::forcePause() {
    if (state == GameState::PLAYING) {
        state = GameState::PAUSED;
        pauseSelection = 0;
        saveHighScore();
        sound.stopMusic();
    }
}

void Game::triggerFadeTo(GameState target, bool newGame) {
    if (fadeDir == 1) return;
    nextState = target;
    pendingNewGame = newGame;
    fadeDir = 1;
}

void Game::loadHighScore() {
    stats = SaveData{};
    highScore = 0;
    FILE* f = std::fopen("sdmc:/centipede_save.dat", "rb");
    if (f) {
        u32 firstWord = 0;
        if (std::fread(&firstWord, sizeof(u32), 1, f) == 1) {
            std::rewind(f);
            if (firstWord == 0x43454E54) {
                // Legge in sicurezza anche salvataggi creati con versioni precedenti (v2)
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
        saveHighScore();
    }

    highScore = stats.highScore;
    sound.setAudioMode(stats.audioMode);
}

void Game::saveHighScore() {
    if (highScore > stats.highScore) {
        stats.highScore = highScore;
    }
    if (level > stats.maxLevel) {
        stats.maxLevel = level;
    }
    FILE* f = std::fopen("sdmc:/centipede_save.dat", "wb");
    if (f) {
        std::fwrite(&stats, sizeof(SaveData), 1, f);
        std::fclose(f);
    }
}

void Game::handleMenuActions(const MenuActions& actions) {
    if (actions.resetStats) {
        char savedName[11];
        char savedId[25];
        std::memcpy(savedName, stats.playerName, sizeof(savedName));
        std::memcpy(savedId, stats.consoleId, sizeof(savedId));
        stats = SaveData{};
        stats.highScore = highScore;
        std::memcpy(stats.playerName, savedName, sizeof(savedName));
        std::memcpy(stats.consoleId, savedId, sizeof(savedId));
        saveHighScore();
    }
    if (actions.editName) {
        if (leaderboard.promptPlayerName(stats.playerName, stats.playerName)) {
            saveHighScore();
        }
    }
    if (actions.refreshRank) {
        leaderboard.fetchTop10();
    }
    if (actions.submitRank && stats.highScore > 0) {
        if (std::strcmp(stats.playerName, "PLAYER") == 0) {
            leaderboard.promptPlayerName(stats.playerName, stats.playerName);
            saveHighScore();
        }
        leaderboard.submitScore(stats.consoleId, stats.playerName, stats.highScore, stats.maxLevel);
    }
}

void Game::spawnExplosion(float x, float y, u32 color, int count) {
    for (int i = 0; i < count; i++) {
        float angle = (static_cast<float>(std::rand() % 360)) * 3.14159f / 180.0f;
        float speed = 0.8f + (static_cast<float>(std::rand() % 25)) / 10.0f;
        Particle p;
        p.x = x;
        p.y = y;
        p.vx = std::cos(angle) * speed;
        p.vy = std::sin(angle) * speed;
        p.life = 14 + (std::rand() % 12);
        p.maxLife = p.life;
        p.size = 2.0f + (std::rand() % 3);
        p.color = color;
        particles.push_back(p);
    }
}

void Game::spawnPopup(float x, float y, const char* label, u32 color) {
    FloatingPopup fp;
    fp.x = x;
    fp.y = y;
    fp.life = 36;
    fp.text = label;
    fp.color = color;
    popups.push_back(fp);
}

void Game::startNewGame() {
    powerUpCooldown = 0;
    score = 0;
    isBonusStage = false;
    bonusTimer = 0;
    bonusKills = 0;
    bonusSummaryTimer = 0;
    newRecordAchieved = false;
    nextExtraLife = 12000;
    lives = 3;
    level = 1;
    combo = 1;
    comboTimer = 0;
    pauseSelection = 0;
    menu.reset();
    particles.clear();
    popups.clear();
    drops.clear();
    stats.gamesPlayed++;
    state = GameState::PLAYING;
    sound.play(SFX_POWERUP);
    startLevel(level);
}

void Game::startLevel(int lvl) {
    if (lvl > stats.maxLevel) {
        stats.maxLevel = lvl;
    }

    isBonusStage = (lvl % 4 == 0);
    bonusKills = 0;

    if (isBonusStage) {
        grid.saveState();
        grid.clearAll();
        bonusTimer = 1200; // 20 seconds at 60 FPS
        player.reset();
        player.activateDoubleShot(1200); // Free Double Laser during the entire bonus stage!
        drops.clear();
        enemies.spawnBonusWave(lvl);
        levelBannerText = "BONUS STAGE! 20s";
        levelBannerTimer = 110;
        saveHighScore();
        return;
    }

    if (lvl == 1) {
        grid.init(1);
    } else {
        score += grid.repairAll();
    }
    if (score > highScore) {
        highScore = score;
    }
    saveHighScore();
    player.reset();
    drops.clear();
    enemies.spawnLevel(lvl);

    char buf[64];
    if (lvl % 5 == 0 && lvl >= 6) {
        std::snprintf(buf, sizeof(buf), "LEVEL %d - TRIPLE FRENZY!", lvl);
    } else if (lvl % 5 == 0) {
        std::snprintf(buf, sizeof(buf), "LEVEL %d - TWIN FRENZY!", lvl);
    } else if (lvl == 6) {
        std::snprintf(buf, sizeof(buf), "LEVEL %d - TRIPLE WAVE!", lvl);
    } else if (lvl == 3) {
        std::snprintf(buf, sizeof(buf), "LEVEL %d - TWIN WAVE!", lvl);
    } else {
        std::snprintf(buf, sizeof(buf), "LEVEL %d", lvl);
    }
    levelBannerText = buf;
    levelBannerTimer = 95;
}

void Game::update(u32 kDown, u32 kHeld) {
    animTimer++;

    if (shakeTimer > 0) {
        shakeTimer--;
        shakeX = static_cast<float>((std::rand() % 5) - 2);
        shakeY = static_cast<float>((std::rand() % 5) - 2);
    } else {
        shakeX = 0.0f;
        shakeY = 0.0f;
    }

    for (int i = static_cast<int>(particles.size()) - 1; i >= 0; i--) {
        particles[i].x += particles[i].vx;
        particles[i].y += particles[i].vy;
        particles[i].vx *= 0.94f;
        particles[i].vy *= 0.94f;
        particles[i].life--;
        if (particles[i].life <= 0) particles.erase(particles.begin() + i);
    }

    for (int i = static_cast<int>(popups.size()) - 1; i >= 0; i--) {
        popups[i].y -= 0.6f;
        popups[i].life--;
        if (popups[i].life <= 0) popups.erase(popups.begin() + i);
    }

    // Fade (Fade-in / Fade-out)
    if (fadeDir == -1) {
        fadeAlpha -= 0.07f;
        if (fadeAlpha <= 0.0f) {
            fadeAlpha = 0.0f;
            fadeDir = 0;
        }
    } else if (fadeDir == 1) {
        fadeAlpha += 0.08f;
        if (fadeAlpha >= 1.0f) {
            fadeAlpha = 1.0f;
            fadeDir = -1;
            if (pendingNewGame) {
                pendingNewGame = false;
                startNewGame();
            } else {
                state = nextState;
                if (state == GameState::TITLE) titleCentipedeX = -20.0f;
            }
        }
        return;
    }

    bool screenTapped = (kDown & KEY_TOUCH) != 0;
    touchPosition tapPos = {0, 0};
    if (screenTapped) {
        hidTouchRead(&tapPos);
    }

    if (state == GameState::TITLE) {
        sound.stopMusic();
        titleCentipedeX += 2.2f;
        if (titleCentipedeX > Config::TOP_WIDTH + 150.0f) {
            titleCentipedeX = -20.0f;
        }

        // Tap the audio bar at the bottom (y: 212..236) to cycle through ALL -> SFX ONLY -> MUTED
        if (screenTapped && tapPos.px >= 40 && tapPos.px <= 280 && tapPos.py >= 212 && tapPos.py <= 236) {
            int nextMode = (sound.getAudioMode() + 1) % 3;
            sound.setAudioMode(nextMode);
            stats.audioMode = nextMode;
            saveHighScore();
            if (nextMode != 2) sound.play(SFX_MUSHROOM);
        }

        bool tapStart = screenTapped && (tapPos.px >= 20 && tapPos.px <= 300 && tapPos.py >= 80 && tapPos.py <= 125);
        if ((kDown & KEY_A) || tapStart) {
            sound.play(SFX_POWERUP);
            triggerFadeTo(GameState::PLAYING, true);
        }
        return;
    }

    if (state == GameState::PAUSED) {
        sound.stopMusic();

        MenuActions actions;
        menu.update(kDown, screenTapped, tapPos, true, actions, sound);
        handleMenuActions(actions);

        if ((kDown & KEY_START) || ((kDown & KEY_X) && menu.getActiveTab() != 3)) {
            menu.reset();
            state = GameState::PLAYING;
            waitReleaseFire = true;
            sound.setMusic(enemies.isEnragedActive() ? BGM_FRENZY : BGM_NORMAL);
            return;
        }

        if (menu.getActiveTab() == 0) {
            if (kDown & (KEY_UP | KEY_DOWN)) {
                pauseSelection = 1 - pauseSelection;
                sound.play(SFX_MUSHROOM);
            }
            if (screenTapped && tapPos.px >= 40 && tapPos.px <= 280) {
                if (tapPos.py >= 164 && tapPos.py <= 190) {
                    pauseSelection = 0;
                    state = GameState::PLAYING;
                    waitReleaseFire = true;
                                        sound.setMusic(enemies.isEnragedActive() ? BGM_FRENZY : BGM_NORMAL);
                    return;
                } else if (tapPos.py >= 191 && tapPos.py <= 216) {
                    pauseSelection = 1;
                    sound.play(SFX_MUSHROOM);
                    triggerFadeTo(GameState::TITLE, false);
                    return;
                }
            }
            if (kDown & KEY_A) {
                if (pauseSelection == 0) {
                    state = GameState::PLAYING;
                    waitReleaseFire = true;
                    sound.setMusic(enemies.isEnragedActive() ? BGM_FRENZY : BGM_NORMAL);
                } else {
                    sound.play(SFX_MUSHROOM);
                    triggerFadeTo(GameState::TITLE, false);
                }
            }
        }
        return;
    }

    if (state == GameState::GAME_OVER) {
        sound.stopMusic();
        bool tapRetry = screenTapped && (tapPos.px >= 30 && tapPos.px <= 290 && tapPos.py >= 168 && tapPos.py <= 193);
        bool tapMenu  = screenTapped && (tapPos.px >= 30 && tapPos.px <= 290 && tapPos.py >= 194 && tapPos.py <= 218);
        if ((kDown & KEY_A) || tapRetry) {
            sound.play(SFX_POWERUP);
            triggerFadeTo(GameState::PLAYING, true);
        } else if ((kDown & KEY_B) || tapMenu) {
            sound.play(SFX_MUSHROOM);
            triggerFadeTo(GameState::TITLE, false);
        }
        return;
    }

    // ACTIVE MATCH
    if (kDown & (KEY_START | KEY_X)) {
        state = GameState::PAUSED;
        pauseSelection = 0;
        saveHighScore();
        sound.stopMusic();
        return;
    }

    MenuActions actions;
    menu.update(kDown, screenTapped, tapPos, false, actions, sound);
    handleMenuActions(actions);

    // If you've switched to STATS, INFO, or RANK, put the game on PAUSE
    if (menu.getActiveTab() != 0) {
        state = GameState::PAUSED;
        pauseSelection = 0;
        saveHighScore();
        sound.stopMusic();
        return;
    }

    sound.setMusic((isBonusStage || enemies.isEnragedActive()) ? BGM_FRENZY : BGM_NORMAL);

    if (levelBannerTimer > 0) levelBannerTimer--;
    if (bonusSummaryTimer > 0) bonusSummaryTimer--;
    if (powerUpCooldown > 0) powerUpCooldown--;

    if (comboTimer > 0) {
        comboTimer--;
        if (comboTimer == 0) combo = 1;
    }

    // Prevent accidental touch input if you're tapping the tab bar at the top
    u32 playerKDown = kDown;
    u32 playerKHeld = kHeld;
    if (kHeld & KEY_TOUCH) {
        touchPosition curTouch;
        hidTouchRead(&curTouch);
        if (curTouch.py <= 30) {
            playerKDown &= ~KEY_TOUCH;
            playerKHeld &= ~KEY_TOUCH;
        }
    }

    // Interactive bottom bar on the GAME tab (y: 212..236)
    if (menu.getActiveTab() == 0 && screenTapped && tapPos.py >= 212 && tapPos.py <= 236) {
        if (tapPos.px >= 35 && tapPos.px <= 135) {
            state = GameState::PAUSED;
            pauseSelection = 0;
            saveHighScore();
            sound.stopMusic();
            return;
        } else if (tapPos.px >= 140 && tapPos.px <= 205) {
            MenuActions dummyActions;
            menu.update(KEY_L, false, tapPos, false, dummyActions, sound);
            state = GameState::PAUSED;
            pauseSelection = 0;
            saveHighScore();
            sound.stopMusic();
            return;
        } else if (tapPos.px >= 210 && tapPos.px <= 295) {
            int nextMode = (sound.getAudioMode() + 1) % 3;
            sound.setAudioMode(nextMode);
            stats.audioMode = nextMode;
            saveHighScore();
            if (nextMode != 2) sound.play(SFX_MUSHROOM);
        }
        playerKDown &= ~KEY_TOUCH;
        playerKHeld &= ~KEY_TOUCH;
    }

    bool missedShot = false;
    player.update(playerKDown, playerKHeld, grid, missedShot, sound);
    if (missedShot) {
        combo = 1;
        comboTimer = 0;
    }

    for (const auto& b : player.getBullets()) {
        if (b.active && (animTimer % 2 == 0)) {
            Particle trail;
            trail.x = b.x + ((std::rand() % 3) - 1);
            trail.y = b.y + 6.0f;
            trail.vx = 0.0f;
            trail.vy = 0.8f;
            trail.life = 7;
            trail.maxLife = 7;
            trail.size = 2.0f;
            trail.color = player.isDoubleShotActive() ? C2D_Color32(80, 230, 255, 220) : C2D_Color32(255, 160, 20, 200);
            particles.push_back(trail);
        }
    }

    for (auto& b : player.getBullets()) {
        if (!b.active) continue;
        bool destroyed = false;
        float hitY = b.y - 4.0f;
        bool hit = grid.hitAtPixel(b.x, hitY, destroyed);
        if (!hit) {
            hitY = b.y;
            hit = grid.hitAtPixel(b.x, hitY, destroyed);
        }
        if (hit) {
            b.active = false;
            sound.play(SFX_MUSHROOM);
            spawnExplosion(b.x, hitY, destroyed ? C2D_Color32(255, 70, 70, 255) : C2D_Color32(80, 230, 90, 255), destroyed ? 10 : 5);
            if (destroyed) {
                stats.mushroomsDestroyed++;
                score += 1 * combo;
                if (drops.empty() && powerUpCooldown == 0 && (std::rand() % 100) < 6) {
                    int dropType = 0;
                    if (!player.isShieldActive() && (std::rand() % 100) < 30) {
                        dropType = 1;
                    }
                    drops.push_back({b.x, hitY, dropType});
                    powerUpCooldown = 480;
                }
            }
        }
    }

    for (int i = static_cast<int>(drops.size()) - 1; i >= 0; i--) {
        drops[i].y += 1.35f;
        if (std::fabs(drops[i].x - player.getX()) < 13.0f && std::fabs(drops[i].y - player.getY()) < 13.0f) {
            stats.powerUpsCollected++;
            sound.play(SFX_POWERUP);
            if (drops[i].type == 0) {
                player.activateDoubleShot(480);
                spawnPopup(player.getX(), player.getY() - 12.0f, "DOUBLE SHOT!", C2D_Color32(80, 230, 255, 255));
            } else {
                player.activateShield();
                spawnPopup(player.getX(), player.getY() - 12.0f, "SHIELD!", C2D_Color32(255, 220, 50, 255));
            }
            spawnExplosion(drops[i].x, drops[i].y, C2D_Color32(255, 255, 255, 255), 12);
            drops.erase(drops.begin() + i);
            continue;
        }
        if (drops[i].y > Config::TOP_HEIGHT + 10.0f) {
            drops.erase(drops.begin() + i);
        }
    }

    bool playerHit = false;
    std::vector<HitEvent> events;
    enemies.update(level, grid, player, sound, playerHit, events);

    for (const auto& ev : events) {
        if (ev.isEnemyKill) {
            if (isBonusStage) bonusKills++;
            sound.play(SFX_ENEMY_HIT);
            if (combo < 4) combo++;
            comboTimer = 150;

            if (ev.type == EnemyType::CENTIPEDE) stats.centipedesKilled++;
            else if (ev.type == EnemyType::SPIDER) stats.spidersKilled++;
            else if (ev.type == EnemyType::FLEA) stats.fleasKilled++;
            else if (ev.type == EnemyType::SCORPION) stats.scorpionsKilled++;
        }
        int finalPts = ev.basePoints * combo;
        score += finalPts;
        spawnExplosion(ev.x, ev.y, ev.color, 14);

        char ptsBuf[32];
        if (combo > 1) std::snprintf(ptsBuf, sizeof(ptsBuf), "+%d (x%d)", finalPts, combo);
        else std::snprintf(ptsBuf, sizeof(ptsBuf), "+%d", finalPts);
        spawnPopup(ev.x, ev.y - 6.0f, ptsBuf, ev.color);

        if (ev.basePoints >= 100) shakeTimer = 5;
    }

    if (score > highScore) {
        highScore = score;
        newRecordAchieved = true;
    }

    if (score >= nextExtraLife) {
        if (lives < 6) {
            lives++;
            sound.play(SFX_POWERUP);
            spawnPopup(player.getX(), player.getY() - 14.0f, "1UP!", C2D_Color32(80, 255, 255, 255));
        }
        nextExtraLife += 12000;
    }

    if (playerHit) {
        if (isBonusStage) {
            sound.play(SFX_MUSHROOM);
            spawnExplosion(player.getX(), player.getY(), C2D_Color32(255, 160, 40, 255), 14);
            spawnPopup(player.getX(), player.getY() - 12.0f, "STUNNED!", C2D_Color32(255, 160, 40, 255));
            shakeTimer = 6;
            combo = 1;
            comboTimer = 0;
            player.reset();
            player.activateDoubleShot(bonusTimer);
            return;
        }

        if (player.consumeShield()) {
            sound.play(SFX_POWERUP);
            spawnExplosion(player.getX(), player.getY(), C2D_Color32(80, 220, 255, 255), 18);
            spawnPopup(player.getX(), player.getY() - 12.0f, "SHIELD SAVED!", C2D_Color32(80, 220, 255, 255));
            shakeTimer = 8;
        } else {
            sound.play(SFX_PLAYER_HIT);
            spawnExplosion(player.getX(), player.getY(), C2D_Color32(255, 240, 120, 255), 24);
            shakeTimer = 14;
            combo = 1;
            comboTimer = 0;
            lives--;
            if (lives <= 0) {
                state = GameState::GAME_OVER;
                saveHighScore();
                sound.stopMusic();

                if (newRecordAchieved && score > 0) {
                    if (std::strcmp(stats.playerName, "PLAYER") == 0) {
                        leaderboard.promptPlayerName(stats.playerName, stats.playerName);
                        saveHighScore();
                    }
                    leaderboard.submitScore(stats.consoleId, stats.playerName, score, level);
                }
            } else {
                score += grid.repairAll();
                enemies.clearTransientEnemies();
                player.reset();
            }
            return;
        }
    }

    if (isBonusStage) {
        if (bonusTimer > 0) {
            bonusTimer--;
        } else {
            int stageReward = bonusKills * 150 + (bonusKills >= 15 ? 1000 : 0);
            score += stageReward;
            if (score > highScore) {
                highScore = score;
                                newRecordAchieved = true;
            }
            char sumBuf[64];
            std::snprintf(sumBuf, sizeof(sumBuf), "BONUS +%d PTS (%d KILLS)!", stageReward, bonusKills);
            bonusSummaryText = sumBuf;
            bonusSummaryTimer = 140;

            sound.play(SFX_LEVEL_UP);
            grid.restoreState();
            isBonusStage = false;
            level++;
            startLevel(level);
        }
    } else if (enemies.isCentipedeCleared()) {
        sound.play(SFX_LEVEL_UP);
        level++;
        startLevel(level);
    }
}

void Game::drawText(C2D_TextBuf buf, const char* str, float x, float y, float scale, u32 color, bool center, bool rightAlign) {
    (void)buf;
    float arcadeScale = 1.0f;
    if (scale >= 1.20f)      arcadeScale = 3.0f; // Title CENTIPEDE (24px)
    else if (scale >= 0.70f) arcadeScale = 1.75f; // Banner / Game Over / Large Scores (14px)
    else if (scale >= 0.55f) arcadeScale = 1.25f; // Card Titles / Enemy Names (10px)
    else                     arcadeScale = 1.0f;  // Crystal-clear 8x8 descriptive text!

    ArcadeFont::drawText(str, x, y, arcadeScale, color, center, rightAlign, 0.50f);
}

void Game::renderTop(float eyeOffset) {
    if (topTextBuf) {
        C2D_TextBufClear(topTextBuf);
    }

    float e = eyeOffset * 0.65f;

    u32 green  = C2D_Color32(50, 235, 80, 255);
    u32 yellow = C2D_Color32(255, 232, 0, 255);
    u32 gray   = C2D_Color32(180, 180, 200, 255);

    int topW = static_cast<int>(Config::TOP_WIDTH);
    int topH = static_cast<int>(Config::TOP_HEIGHT);

    if (state == GameState::TITLE) {
        int frame = (animTimer / 6) % 2;

        for (int i = 0; i < 32; i++) {
            float sx = static_cast<float>((i * 73 + 19) % topW);
            float sy = static_cast<float>((i * 41 + 11 + (animTimer / 4)) % topH);
            u8 lum = (i % 3 == 0) ? 90 : 45;
            C2D_DrawRectSolid(sx - e * 2.0f, sy, -0.5f, 1.5f, 1.5f, C2D_Color32(lum, lum + 15, lum + 35, 255));
        }

        if (spriteSheet) {
            float decoX[4] = {48.0f, 352.0f, 72.0f, 328.0f};
            float decoY[4] = {48.0f, 48.0f, 185.0f, 185.0f};
            for (int i = 0; i < 4; i++) {
                C2D_Sprite mSpr;
                C2D_SpriteFromSheet(&mSpr, spriteSheet, sprites_mushroom_4_idx);
                C2D_SpriteSetCenter(&mSpr, 0.5f, 0.5f);
                C2D_SpriteSetPos(&mSpr, decoX[i], decoY[i]);
                drawBrightSprite(&mSpr);
            }

            for (int i = 10; i >= 1; i--) {
                int segFrame = (frame + i) % 2;
                size_t bodyIdx = (segFrame == 0) ? sprites_centipede_body_0_idx : sprites_centipede_body_1_idx;
                C2D_Sprite bSpr;
                C2D_SpriteFromSheet(&bSpr, spriteSheet, bodyIdx);
                C2D_SpriteSetCenter(&bSpr, 0.5f, 0.5f);
                C2D_SpriteSetPos(&bSpr, titleCentipedeX - (i * 10.5f) + e * 0.45f, 145.0f);
                drawBrightSprite(&bSpr);
            }

            size_t headIdx = (frame == 0) ? sprites_centipede_head_0_idx : sprites_centipede_head_1_idx;
            C2D_Sprite hSpr;
            C2D_SpriteFromSheet(&hSpr, spriteSheet, headIdx);
            C2D_SpriteSetCenter(&hSpr, 0.5f, 0.5f);
            C2D_SpriteSetPos(&hSpr, titleCentipedeX + e * 0.60f, 145.0f);
            drawBrightSprite(&hSpr);
        }

        drawText(topTextBuf, "CENTIPEDE", 203.0f, 67.0f, 1.38f, C2D_Color32(10, 75, 25, 255), true);
        drawText(topTextBuf, "CENTIPEDE", 200.0f + e * 0.90f, 64.0f, 1.38f, green, true);
        drawText(topTextBuf, "3DS ARCADE EDITION", 200.0f + e * 0.55f, 106.0f, 0.55f, yellow, true);
        drawText(topTextBuf, "v1.2", 18.0f, 216.0f, 0.55f, gray, false, false);
        drawText(topTextBuf, "by Cuki", 382.0f, 216.0f, 0.55f, gray, false, true);

        if (fadeAlpha > 0.0f) {
            u8 a = static_cast<u8>(fadeAlpha * 255.0f);
            C2D_DrawRectSolid(0.0f, 0.0f, 0.99f, Config::TOP_WIDTH, Config::TOP_HEIGHT, C2D_Color32(0, 0, 0, a));
        }
        return;
    }

    for (int i = 0; i < 24; i++) {
        float sx = static_cast<float>((i * 73 + 19) % topW);
        float sy = static_cast<float>((i * 41 + 11 + (animTimer / 5)) % topH);
        C2D_DrawRectSolid(sx + shakeX - e * 2.2f, sy + shakeY, -0.6f, 1.5f, 1.5f, C2D_Color32(35, 45, 70, 255));
    }
    for (int i = 0; i < 16; i++) {
        float sx = static_cast<float>((i * 97 + 43) % topW);
        float sy = static_cast<float>((i * 59 + 23 + (animTimer / 3)) % topH);
        C2D_DrawRectSolid(sx + shakeX - e * 1.2f, sy + shakeY, -0.5f, 1.5f, 1.5f, C2D_Color32(60, 80, 115, 255));
    }

    grid.render(spriteSheet, shakeX, shakeY);
    enemies.render(spriteSheet, animTimer, shakeX + e * 0.45f, shakeY, e * 0.15f);

    if (state != GameState::GAME_OVER) {
        player.render(spriteSheet, animTimer, shakeX + e * 0.45f, shakeY, 0.0f);
    }

    if (spriteSheet) {
        for (const auto& d : drops) {
            size_t pIdx = (d.type == 0) ? sprites_doublelaser_idx : sprites_shield_idx;
            C2D_Sprite pSpr;
            C2D_SpriteFromSheet(&pSpr, spriteSheet, pIdx);
            C2D_SpriteSetCenter(&pSpr, 0.5f, 0.5f);
            C2D_SpriteSetPos(&pSpr, d.x + shakeX + e * 0.65f, d.y + shakeY);
            drawBrightSprite(&pSpr);
        }
    }

    for (const auto& p : particles) {
        float alpha = static_cast<float>(p.life) / static_cast<float>(p.maxLife);
        u8 a = static_cast<u8>(alpha * 255.0f);
        u32 col = (p.color & 0x00FFFFFF) | (static_cast<u32>(a) << 24);
        C2D_DrawRectSolid(p.x - p.size * 0.5f + shakeX + e * 0.80f, p.y - p.size * 0.5f + shakeY, 0.7f, p.size, p.size, col);
    }

    for (const auto& fp : popups) {
        drawText(topTextBuf, fp.text.c_str(), fp.x + shakeX + e * 0.80f, fp.y + shakeY, 0.45f, fp.color, true);
    }

    if (isBonusStage && state == GameState::PLAYING) {
        int secsLeft = (bonusTimer + 59) / 60;
        char tBuf[32];
        std::snprintf(tBuf, sizeof(tBuf), "BONUS: %02ds", secsLeft);
        u32 timerCol = (secsLeft <= 5 && (animTimer / 8) % 2 == 0) ? C2D_Color32(255, 70, 70, 255) : C2D_Color32(70, 235, 255, 255);
        drawText(topTextBuf, tBuf, 200.0f + e * 0.80f, 8.0f, 0.65f, timerCol, true);
    }

    if (levelBannerTimer > 0 && state == GameState::PLAYING) {
        u32 bannerCol = isBonusStage ? C2D_Color32(70, 235, 255, 255)
                      : ((level % 5 == 0) ? C2D_Color32(255, 90, 50, 255) : yellow);
        drawText(topTextBuf, levelBannerText.c_str(), 200.0f + e * 0.80f, 102.0f, 0.80f, bannerCol, true);
    } else if (bonusSummaryTimer > 0 && state == GameState::PLAYING) {
        drawText(topTextBuf, bonusSummaryText.c_str(), 200.0f + e * 0.80f, 76.0f, 0.68f, C2D_Color32(80, 255, 140, 255), true);
    }

    if (fadeAlpha > 0.0f) {
        u8 a = static_cast<u8>(fadeAlpha * 255.0f);
        C2D_DrawRectSolid(0.0f, 0.0f, 0.99f, Config::TOP_WIDTH, Config::TOP_HEIGHT, C2D_Color32(0, 0, 0, a));
    }
}

void Game::renderBottom() {
    if (botTextBuf) {
        C2D_TextBufClear(botTextBuf);
    }

    u32 white  = C2D_Color32(255, 255, 255, 255);
    u32 yellow = C2D_Color32(255, 232, 0, 255);
    u32 green  = C2D_Color32(50, 230, 80, 255);
    u32 cyan   = C2D_Color32(70, 220, 255, 255);
    u32 orange = C2D_Color32(255, 110, 40, 255);
    u32 red    = C2D_Color32(255, 65, 65, 255);
    u32 gray   = C2D_Color32(150, 155, 175, 255);
    u32 cardBg = C2D_Color32(24, 28, 44, 255);
    u32 border = C2D_Color32(55, 65, 95, 255);

    char buf[64];

    if (state == GameState::TITLE) {
        C2D_DrawRectSolid(20.0f, 20.0f, 0.1f, 280.0f, 44.0f, cardBg);
        std::snprintf(buf, sizeof(buf), "HIGH SCORE: %06d", highScore);
        drawText(botTextBuf, buf, 160.0f, 32.0f, 0.68f, yellow, true);

        C2D_DrawRectSolid(30.0f, 84.0f, 0.1f, 260.0f, 38.0f, cardBg);
        if ((animTimer / 22) % 2 == 0) {
            drawText(botTextBuf, "PRESS A TO START", 160.0f, 94.0f, 0.72f, green, true);
        }

        C2D_DrawRectSolid(20.0f, 140.0f, 0.1f, 280.0f, 74.0f, cardBg);
        drawText(botTextBuf, "CONTROLS", 160.0f, 146.0f, 0.50f, cyan, true);
        drawText(botTextBuf, "D-PAD / CIRCLE PAD / TOUCH: MOVE", 160.0f, 165.0f, 0.44f, gray, true);
        drawText(botTextBuf, "A / B / R: FIRE   SELECT: EXIT", 160.0f, 182.0f, 0.44f, gray, true);
        drawText(botTextBuf, "POWER-UPS: DOUBLE LASER & SHIELD", 160.0f, 198.0f, 0.42f, yellow, true);

        const char* audioLbl = (sound.getAudioMode() == 0) ? "AUDIO: ALL (TAP)"
                             : (sound.getAudioMode() == 1) ? "AUDIO: SFX ONLY (TAP)"
                                                           : "AUDIO: MUTED (TAP)";
        u32 audioCol = (sound.getAudioMode() == 2) ? red : green;
        drawText(botTextBuf, audioLbl, 160.0f, 220.0f, 0.44f, audioCol, true);

        if (fadeAlpha > 0.0f) {
            u8 a = static_cast<u8>(fadeAlpha * 255.0f);
            C2D_DrawRectSolid(0.0f, 0.0f, 0.99f, Config::BOT_WIDTH, Config::BOT_HEIGHT, C2D_Color32(0, 0, 0, a));
        }
        return;
    }

    // Tab bar (GAME | STATS | INFO | RANK) during the game and when paused
    menu.renderTabBar(botTextBuf);

    if (menu.getActiveTab() != 0 && (state == GameState::PLAYING || state == GameState::PAUSED)) {
        menu.renderSubTabContent(botTextBuf, spriteSheet, animTimer, stats, leaderboard);
        if (fadeAlpha > 0.0f) {
            u8 a = static_cast<u8>(fadeAlpha * 255.0f);
            C2D_DrawRectSolid(0.0f, 0.0f, 0.99f, Config::BOT_WIDTH, Config::BOT_HEIGHT, C2D_Color32(0, 0, 0, a));
        }
        return;
    }

    // --- TAB 0: GAME ---
    C2D_DrawRectSolid(12.0f, 34.0f, 0.1f, 144.0f, 44.0f, cardBg);
    drawText(botTextBuf, "SCORE", 20.0f, 38.0f, 0.44f, cyan);
    std::snprintf(buf, sizeof(buf), "%06d", score);
    drawText(botTextBuf, buf, 20.0f, 53.0f, 0.68f, white);

    C2D_DrawRectSolid(164.0f, 34.0f, 0.1f, 144.0f, 44.0f, cardBg);
        drawText(botTextBuf, "HIGH SCORE", 172.0f, 38.0f, 0.44f, yellow);
    std::snprintf(buf, sizeof(buf), "%06d", highScore);
    drawText(botTextBuf, buf, 172.0f, 53.0f, 0.68f, yellow);

    C2D_DrawRectSolid(12.0f, 84.0f, 0.1f, 296.0f, 46.0f, cardBg);
    if (isBonusStage) {
        drawText(botTextBuf, "BONUS", 20.0f, 89.0f, 0.58f, cyan);
        std::snprintf(buf, sizeof(buf), "KILLS: %d", bonusKills);
        drawText(botTextBuf, buf, 114.0f, 89.0f, 0.58f, yellow);
    } else {
        std::snprintf(buf, sizeof(buf), "LVL %d", level);
        drawText(botTextBuf, buf, 20.0f, 89.0f, 0.58f, green);

        if (spriteSheet) {
            C2D_Sprite spr;
            C2D_SpriteFromSheet(&spr, spriteSheet, sprites_player_idx);
            C2D_SpriteSetCenter(&spr, 0.5f, 0.5f);
            C2D_SpriteSetPos(&spr, 102.0f, 97.0f);
            C2D_SpriteSetDepth(&spr, 0.5f);
            drawBrightSprite(&spr);
        }
        std::snprintf(buf, sizeof(buf), "x%d", lives);
        drawText(botTextBuf, buf, 114.0f, 89.0f, 0.58f, white);
    }

    if (combo > 1) {
        std::snprintf(buf, sizeof(buf), "COMBO x%d", combo);
        drawText(botTextBuf, buf, 300.0f, 89.0f, 0.54f, orange, false, true);
    } else if (isBonusStage) {
        drawText(botTextBuf, "20s RUSH", 300.0f, 89.0f, 0.54f, cyan, false, true);
    } else if (enemies.isEnragedActive()) {
        drawText(botTextBuf, "FRENZY!", 300.0f, 89.0f, 0.54f, red, false, true);
    }

    if (isBonusStage) {
        float timeProg = static_cast<float>(bonusTimer) / 1200.0f;
        if (timeProg < 0.0f) timeProg = 0.0f;
        if (timeProg > 1.0f) timeProg = 1.0f;

        drawText(botTextBuf, "TIME", 20.0f, 112.0f, 0.40f, cyan);
        C2D_DrawRectSolid(58.0f, 115.0f, 0.2f, 240.0f, 6.0f, border);
        C2D_DrawRectSolid(58.0f, 115.0f, 0.3f, 240.0f * timeProg, 6.0f, yellow);
    } else {
        int prevThreshold = nextExtraLife - 12000;
        float progress = static_cast<float>(score - prevThreshold) / 12000.0f;
        if (progress < 0.0f) progress = 0.0f;
        if (progress > 1.0f) progress = 1.0f;

        drawText(botTextBuf, "1UP", 20.0f, 112.0f, 0.40f, gray);
        C2D_DrawRectSolid(50.0f, 115.0f, 0.2f, 248.0f, 6.0f, border);
        C2D_DrawRectSolid(50.0f, 115.0f, 0.3f, 248.0f * progress, 6.0f, cyan);
    }

    // PAUSE MENU
    if (state == GameState::PAUSED) {
        C2D_DrawRectSolid(40.0f, 136.0f, 0.2f, 240.0f, 88.0f, cardBg);
        drawText(botTextBuf, "PAUSED", 160.0f, 141.0f, 0.72f, yellow, true);

        const char* opt0 = (pauseSelection == 0) ? "> RESUME <" : "RESUME";
        const char* opt1 = (pauseSelection == 1) ? "> QUIT <"   : "QUIT";

        drawText(botTextBuf, opt0, 160.0f, 170.0f, 0.64f, (pauseSelection == 0) ? green : white, true);
        drawText(botTextBuf, opt1, 160.0f, 196.0f, 0.64f, (pauseSelection == 1) ? red : white, true);

        if (fadeAlpha > 0.0f) {
            u8 a = static_cast<u8>(fadeAlpha * 255.0f);
            C2D_DrawRectSolid(0.0f, 0.0f, 0.99f, Config::BOT_WIDTH, Config::BOT_HEIGHT, C2D_Color32(0, 0, 0, a));
        }
        return;
    }

    // GAME OVER
    if (state == GameState::GAME_OVER) {
        C2D_DrawRectSolid(30.0f, 136.0f, 0.2f, 260.0f, 88.0f, cardBg);
        drawText(botTextBuf, "GAME OVER", 160.0f, 142.0f, 0.84f, red, true);

        if (newRecordAchieved && (animTimer / 12) % 2 == 0) {
            drawText(botTextBuf, "NEW HIGH SCORE!", 160.0f, 168.0f, 0.52f, yellow, true);
        } else if ((animTimer / 20) % 2 == 0) {
            drawText(botTextBuf, "PRESS A TO PLAY AGAIN", 160.0f, 168.0f, 0.54f, white, true);
        }

        drawText(botTextBuf, "PRESS B FOR TITLE MENU", 160.0f, 198.0f, 0.48f, gray, true);

        if (fadeAlpha > 0.0f) {
            u8 a = static_cast<u8>(fadeAlpha * 255.0f);
            C2D_DrawRectSolid(0.0f, 0.0f, 0.99f, Config::BOT_WIDTH, Config::BOT_HEIGHT, C2D_Color32(0, 0, 0, a));
        }
        return;
    }

    // Active power-ups + Trackball Touch area
    if (player.isDoubleShotActive() || player.isShieldActive()) {
        float iconX = (player.isDoubleShotActive() && player.isShieldActive()) ? 147.0f : 160.0f;
        if (spriteSheet) {
            if (player.isDoubleShotActive()) {
                C2D_Sprite dSpr;
                C2D_SpriteFromSheet(&dSpr, spriteSheet, sprites_doublelaser_idx);
                C2D_SpriteSetCenter(&dSpr, 0.5f, 0.5f);
                C2D_SpriteSetPos(&dSpr, iconX, 166.0f);
                C2D_SpriteSetDepth(&dSpr, 0.5f);
                drawBrightSprite(&dSpr);
                iconX += 26.0f;
            }
            if (player.isShieldActive()) {
                C2D_Sprite sSpr;
                C2D_SpriteFromSheet(&sSpr, spriteSheet, sprites_shield_idx);
                C2D_SpriteSetCenter(&sSpr, 0.5f, 0.5f);
                C2D_SpriteSetPos(&sSpr, iconX, 166.0f);
                C2D_SpriteSetDepth(&sSpr, 0.5f);
                drawBrightSprite(&sSpr);
            }
        }

        const char* pText = (player.isDoubleShotActive() && player.isShieldActive()) ? "ACTIVE: DOUBLE LASER + SHIELD"
                          : (player.isDoubleShotActive() ? "ACTIVE: DOUBLE LASER" : "ACTIVE: SHIELD");
        drawText(botTextBuf, pText, 160.0f, 138.0f, 0.46f, cyan, true);
    } else {
        drawText(botTextBuf, "DRAG HERE TO MOVE (TOUCH)", 160.0f, 168.0f, 0.44f, border, true);
    }

    const char* gameAudioLbl = (sound.getAudioMode() == 0) ? "START:PAUSE | L:TABS | SFX:ALL"
                             : (sound.getAudioMode() == 1) ? "START:PAUSE | L:TABS | SFX:ONLY"
                                                           : "START:PAUSE | L:TABS | MUTED";
    drawText(botTextBuf, gameAudioLbl, 160.0f, 217.0f, 0.44f, (sound.getAudioMode() == 2) ? red : gray, true);

    if (fadeAlpha > 0.0f) {
        u8 a = static_cast<u8>(fadeAlpha * 255.0f);
        C2D_DrawRectSolid(0.0f, 0.0f, 0.99f, Config::BOT_WIDTH, Config::BOT_HEIGHT, C2D_Color32(0, 0, 0, a));
    }
}

void Game::cleanup() {
    leaderboard.exit();
    sound.cleanup();

    if (topTextBuf) {
        C2D_TextBufDelete(topTextBuf);
        topTextBuf = nullptr;
    }
    if (botTextBuf) {
        C2D_TextBufDelete(botTextBuf);
        botTextBuf = nullptr;
    }
    if (spriteSheet) {
        C2D_SpriteSheetFree(spriteSheet);
        spriteSheet = nullptr;
    }
}