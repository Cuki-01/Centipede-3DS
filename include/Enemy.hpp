#pragma once
#include <3ds.h>
#include <citro2d.h>
#include <vector>
#include <deque>
#include "MushroomGrid.hpp"
#include "Player.hpp"
#include "SoundManager.hpp"

enum class WaveStyle {
    NORMAL,
    TWIN,
    THREE,
    FRENZY
};

enum class EnemyType {
    NONE,
    CENTIPEDE,
    SPIDER,
    FLEA,
    SCORPION
};

struct PathPoint {
    float x, y;
    int dirX;
    float angle = 0.0f;
};

struct CentipedeSegment {
    float x, y;
    int dirX;
    float angle = 0.0f;
    bool isHead;
    int hp = 1;
    int hitFlash = 0;
    int colorSlot = 0; // 0 = Green, 1 = Red, 2 = Orange, 3 = Fuchsia
};

struct CentipedeTrain {
    std::vector<CentipedeSegment> segments;
    std::deque<PathPoint> path;
    int dirX = 1;
    int dirY = 1;
    bool turning = false;
    bool justTurned = false;
    bool poisonDiving = false;
    bool inPlayerZone = false;
    float targetY = 10.0f;
    float climbTopY = 42.0f;
    int aiTimer = 90;
    int stuckTurns = 0;
    int lastTurnRow = -1;
    int escapeCol = -1;
    int escapeRow = -1;
    WaveStyle style = WaveStyle::NORMAL;
    bool isBoss = false;
    bool hyperFrenzy = false;
};

struct Spider {
    bool active = false;
    float x = 0.0f, y = 0.0f;
    float vx = 0.0f, vy = 0.0f;
    int travelDir = 1;
    int moveTimer = 0;
    int spawnTimer = 180;
    int soundTimer = 0;
    int bouncesLeft = 0;
};

struct Flea {
    bool active = false;
    float x = 0.0f, y = 0.0f;
    float vy = 0.0f;
    int hp = 2;
    int lastDropRow = -1;
    int spawnTimer = 120;
};

struct Scorpion {
    bool active = false;
    float x = 0.0f, y = 0.0f;
    float vx = 0.0f;
    int dirX = 1;
    int spawnTimer = 300;
};

struct HitEvent {
    float x, y;
    int basePoints;
    u32 color;
    bool isEnemyKill;
    EnemyType type = EnemyType::NONE;
};

class EnemyManager {
public:
    void spawnLevel(int level);
    void spawnBonusWave(int level);
    void clearTransientEnemies();
    void update(int level, MushroomGrid& grid, Player& player, SoundManager& sound, bool& playerHit, std::vector<HitEvent>& events);
    void render(C2D_SpriteSheet sheet, int animTimer, float shakeX, float shakeY, float eyeOffset = 0.0f) const;
    bool isCentipedeCleared() const { return !bonusMode && trains.empty(); }
    bool isEnragedActive() const;
    bool isBonusMode() const { return bonusMode; }
    bool isBossActive() const;
    int getBossHp() const;
    int getBossMaxHp() const { return bossMaxHp; }

private:
    std::vector<CentipedeTrain> trains;
    Spider spider;
    Flea flea;
    Scorpion scorpion;
    int stepSoundTimer = 0;
    int extraHeadTimer = 240;
    bool bonusMode = false;
    int bossMaxHp = 0;

    void spawnTrain(float startX, float startY, int dirX, int length, float speed, WaveStyle style, bool isBoss = false, bool hyperFrenzy = false);
};