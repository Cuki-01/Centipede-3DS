#pragma once
#include <3ds.h>
#include <citro2d.h>
#include <vector>
#include <string>
#include "MushroomGrid.hpp"
#include "Player.hpp"
#include "Enemy.hpp"
#include "SoundManager.hpp"
#include "SaveData.hpp"
#include "Menu.hpp"
#include "LeaderboardManager.hpp"

enum class GameState {
    TITLE,
    PLAYING,
    PAUSED,
    GAME_OVER
};

struct Particle {
    float x, y;
    float vx, vy;
    int life, maxLife;
    float size;
    u32 color;
};

struct FloatingPopup {
    float x, y;
    int life;
    std::string text;
    u32 color;
};

struct PowerUpDrop {
    float x, y;
    int type; // 0 = Double Shot, 1 = Shield
};

class Game {
public:
    void init();
    void update(u32 kDown, u32 kHeld);
    void renderTop(float eyeOffset = 0.0f);
    void renderBottom();
    void forcePause();
    void cleanup();

private:
    C2D_SpriteSheet spriteSheet = nullptr;
    C2D_TextBuf topTextBuf = nullptr;
    C2D_TextBuf botTextBuf = nullptr;

    MushroomGrid grid;
    Player player;
    EnemyManager enemies;
    SoundManager sound;
    Menu menu;
    LeaderboardManager leaderboard;

    GameState state = GameState::TITLE;
    int pauseSelection = 0;
    bool waitReleaseFire = false;

    int score = 0;
    int highScore = 0;
    bool newRecordAchieved = false;
    SaveData stats;
    int nextExtraLife = 12000;
    int lives = 3;
    int level = 1;

    int combo = 1;
    int comboTimer = 0;
    int combo4xStreak = 0;      // Consecutive kills while at 4x combo
    int flawlessWaveStreak = 0; // Consecutive waves cleared without taking a hit

    int powerUpCooldown = 0;

    int animTimer = 0;
    int levelBannerTimer = 0;
    std::string levelBannerText;
    int shakeTimer = 0;
    float shakeX = 0.0f;
    float shakeY = 0.0f;
    float titleCentipedeX = -20.0f;

    // Fade-in / Fade-out Transitions
    float fadeAlpha = 1.0f;
    int fadeDir = -1;
    GameState nextState = GameState::TITLE;
    bool pendingNewGame = false;

    bool isBonusStage = false;
    int bonusTimer = 0;      // 1200 frames = 20 seconds
    int bonusKills = 0;
    int bonusSummaryTimer = 0;
    std::string bonusSummaryText;

    // Achievement / Medal pop-up banner
    int medalBannerTimer = 0;
    std::string medalBannerText;
    std::vector<AchievementFlag> pendingMedals;

    std::vector<Particle> particles;
    std::vector<FloatingPopup> popups;
    std::vector<PowerUpDrop> drops;

    void triggerFadeTo(GameState target, bool newGame = false);
    void triggerAchievement(AchievementFlag flag);
    void loadHighScore();
    void saveHighScore();
    void handleMenuActions(const MenuActions& actions);
    void startNewGame();
    void startLevel(int lvl);
    void spawnExplosion(float x, float y, u32 color, int count);
    void spawnPopup(float x, float y, const char* label, u32 color);
    void drawText(C2D_TextBuf buf, const char* str, float x, float y, float scale, u32 color, bool center = false, bool rightAlign = false);
};