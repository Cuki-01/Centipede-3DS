#include "Enemy.hpp"
#include "Config.hpp"
#include "sprites.h"
#include <cstdlib>
#include <cmath>
#include <queue>
#include <algorithm>

namespace {
    constexpr float HALF_TILE = Config::TILE_SIZE * 0.5f; // 8.0f
    constexpr float MIN_X = 8.0f;                       // Center of column 0
    constexpr float MAX_X = Config::TOP_WIDTH - 8.0f;   // 392.0f (Center of column 24)
    constexpr float MIN_Y = 8.0f;                       // Center line 0
    constexpr float MAX_Y = 232.0f;                     // Center line 14 (14 * 16 + 8)

    inline int pixelToCol(float x) {
        int c = static_cast<int>(x / Config::TILE_SIZE);
        return std::max(0, std::min(Config::GRID_COLS - 1, c));
    }

    inline int pixelToRow(float y) {
        int r = static_cast<int>(y / Config::TILE_SIZE);
        return std::max(0, std::min(Config::GRID_ROWS - 1, r));
    }

    inline float colCenterX(int col) {
        col = std::max(0, std::min(Config::GRID_COLS - 1, col));
        return col * Config::TILE_SIZE + HALF_TILE;
    }

    inline float rowCenterY(int row) {
        row = std::max(0, std::min(Config::GRID_ROWS - 1, row));
        return row * Config::TILE_SIZE + HALF_TILE;
    }

    inline bool isGridCellBlocked(const MushroomGrid& grid, int col, int row) {
        if (col < 0 || col >= Config::GRID_COLS || row < 0 || row >= Config::GRID_ROWS) {
            return true;
        }
        return grid.isBlockedAtPixel(colCenterX(col), rowCenterY(row));
    }

    constexpr int PLAYER_MIN_ROW = static_cast<int>(Config::PLAYER_MIN_Y / Config::TILE_SIZE) - 1;

    void startSmartTurn(CentipedeTrain& tr, CentipedeSegment& head, const MushroomGrid& grid, float speed, bool snapToCenter = true) {
        int curCol = pixelToCol(head.x);
        int curRow = pixelToRow(head.y);
        float snapX = colCenterX(curCol);
        float snapY = rowCenterY(curRow);

        tr.lastTurnRow = curRow;

        if (curRow >= Config::GRID_ROWS - 1) {
            tr.inPlayerZone = true;
            tr.dirY = -1;
        }

        int minAllowedRow = tr.inPlayerZone ? PLAYER_MIN_ROW : curRow;

        if (tr.inPlayerZone && curRow <= PLAYER_MIN_ROW && tr.dirY == -1) {
            tr.dirY = 1;
        }

        int nextRow = curRow + tr.dirY;
        if (nextRow < minAllowedRow) {
            tr.dirY = 1;
            nextRow = curRow + 1;
        } else if (nextRow >= Config::GRID_ROWS) {
            tr.dirY = -1;
            nextRow = curRow - 1;
        }

        if (snapToCenter) {
            head.x = snapX;
            head.y = snapY;
        }

        if (nextRow >= minAllowedRow && nextRow < Config::GRID_ROWS) {
            tr.turning = true;
            tr.targetY = rowCenterY(nextRow);
            return;
        }

        head.x = snapX;
        head.y = snapY;
        tr.turning = false;
        tr.justTurned = true;
    }
}

void EnemyManager::spawnTrain(float startX, float startY, int dirX, int length, float speed, WaveStyle style, bool isBoss, bool hyperFrenzy) {
    if (length <= 0) return;

    float alignedY = rowCenterY(pixelToRow(startY));

    float segmentSpacing = 10.5f;
    size_t followDelay = static_cast<size_t>(std::round(segmentSpacing / speed));
    if (followDelay < 1) followDelay = 1;
    float exactSpacing = followDelay * speed;

    CentipedeTrain train;
    train.dirX = dirX;
    train.dirY = 1;
    train.turning = false;
    train.justTurned = false;
    train.poisonDiving = false;
    train.targetY = alignedY;
    train.climbTopY = Config::PLAYER_MIN_Y - Config::TILE_SIZE + (std::rand() % 2) * Config::TILE_SIZE;
    train.aiTimer = 70 + (std::rand() % 80);
    train.style = style;
    train.isBoss = isBoss;
    train.hyperFrenzy = hyperFrenzy;

    size_t totalPoints = static_cast<size_t>(length) * followDelay + 6;
    for (size_t p = 0; p < totalPoints; p++) {
        float px = startX - (dirX * static_cast<float>(p) * speed);
        if (px < MIN_X) px = MIN_X;
        if (px > MAX_X) px = MAX_X;
        train.path.push_back({px, alignedY, dirX, 0.0f});
    }

    for (int i = 0; i < length; i++) {
        CentipedeSegment seg;
        seg.x = startX - (dirX * i * exactSpacing);
        if (seg.x < MIN_X) seg.x = MIN_X;
        if (seg.x > MAX_X) seg.x = MAX_X;
        seg.y = alignedY;
        seg.dirX = dirX;
        seg.isHead = (i == 0);
        if (isBoss) {
            seg.hp = (i == 0) ? 5 : 3;
            seg.colorSlot = (i == 0) ? 1 : ((i - 1) % 4); // 0=Green, 1=Red, 2=Orange, 3=Fuchsia
        } else {
            seg.hp = 1;
            seg.colorSlot = 0;
        }
        seg.hitFlash = 0;
        train.segments.push_back(seg);
    }

    trains.push_back(train);
}

void EnemyManager::spawnLevel(int level) {
    trains.clear();
    bonusMode = false;
    bossMaxHp = 0;

    float baseSpeed = 1.62f + (level - 1) * 0.13f;
    if (baseSpeed > 3.10f) baseSpeed = 3.10f;

    bool isBossWave        = (level % 11 == 0);
    bool isHyperFrenzyWave = (!isBossWave && (level == 9 || level == 10));
    bool isTripleWave      = (!isBossWave && level >= 6);
    bool isTwinWave        = (!isBossWave && level >= 3 && level < 6);
    bool isFrenzyWave      = (!isBossWave && (level % 5 == 0 || isHyperFrenzyWave));

    float speed = isHyperFrenzyWave ? (baseSpeed * 0.96f)
                : (isFrenzyWave     ? (baseSpeed * 1.20f)
                : (isBossWave       ? (baseSpeed * 1.12f)
                : (isTripleWave     ? (baseSpeed * 0.90f)
                                    : baseSpeed)));

    WaveStyle style = WaveStyle::NORMAL;
    if (isBossWave || isFrenzyWave || isHyperFrenzyWave) style = WaveStyle::FRENZY;
    else if (isTripleWave)                               style = WaveStyle::THREE;
    else if (isTwinWave)                                 style = WaveStyle::TWIN;

    if (isBossWave) {
        int bossLen = 14;
        spawnTrain(200.0f, rowCenterY(0), 1, bossLen, speed, WaveStyle::FRENZY, true, false);
        bossMaxHp = 5 + (bossLen - 1) * 3; // 44 HP total
    } else if (isTripleWave) {
        spawnTrain(136.0f, rowCenterY(0), 1, 7, speed, style, false, isHyperFrenzyWave);
        spawnTrain(Config::TOP_WIDTH - 136.0f, rowCenterY(1), -1, 7, speed, style, false, isHyperFrenzyWave);
        spawnTrain(168.0f, rowCenterY(2), 1, 7, speed, style, false, isHyperFrenzyWave);
    } else if (isTwinWave) {
        spawnTrain(136.0f, rowCenterY(0), 1, 10, speed, style);
        spawnTrain(Config::TOP_WIDTH - 136.0f, rowCenterY(1), -1, 10, speed, style);
    } else {
        int length = 10 + (level - 1) * 2;
        spawnTrain(200.0f, rowCenterY(0), 1, length, speed, style);
    }

    spider.active = false;
    spider.spawnTimer = (level > 4) ? 90 : (180 - level * 20);
    spider.soundTimer = 0;
    spider.travelDir = 1;

    stepSoundTimer = 0;
    extraHeadTimer = 220;

    flea.active = false;
    flea.spawnTimer = 90;

    scorpion.active = false;
    scorpion.spawnTimer = (level >= 4) ? (240 + std::rand() % 180) : 9999;
}

void EnemyManager::spawnBonusWave(int level) {
    (void)level;
    trains.clear();
    bonusMode = true;
    bossMaxHp = 0;

    spider.active = false;
    spider.spawnTimer = 25;
    spider.soundTimer = 0;
    spider.travelDir = 1;

    flea.active = false;
    flea.spawnTimer = 15;

    scorpion.active = false;
    scorpion.spawnTimer = 99999;

    stepSoundTimer = 0;
    extraHeadTimer = 45;
}

void EnemyManager::clearTransientEnemies() {
    spider.active = false;
    spider.spawnTimer = 140;
    flea.active = false;
    flea.spawnTimer = 90;
    scorpion.active = false;
    scorpion.spawnTimer = 280;
}

bool EnemyManager::isEnragedActive() const {
    for (const auto& t : trains) {
        if (t.style == WaveStyle::FRENZY || t.hyperFrenzy) return true;
    }
    return false;
}

bool EnemyManager::isBossActive() const {
    for (const auto& t : trains) {
        if (t.isBoss) return true;
    }
    return false;
}

int EnemyManager::getBossHp() const {
    int total = 0;
    for (const auto& t : trains) {
        if (t.isBoss) {
            for (const auto& seg : t.segments) {
                total += seg.hp;
            }
        }
    }
    return total;
}

void EnemyManager::update(int level, MushroomGrid& grid, Player& player, SoundManager& sound, bool& playerHit, std::vector<HitEvent>& events) {
    playerHit = false;

    for (auto& tr : trains) {
        for (auto& seg : tr.segments) {
            if (seg.hitFlash > 0) seg.hitFlash--;
        }
    }

    if (trains.size() == 1 && trains[0].segments.size() == 1 && !trains[0].isBoss && !trains[0].hyperFrenzy) {
    trains[0].segments[0].isHead = true;
    trains[0].style = WaveStyle::FRENZY;
    }

    float baseSpeed = 1.62f + (level - 1) * 0.13f;
    if (baseSpeed > 3.10f) baseSpeed = 3.10f;

    float segmentSpacing = 10.5f;

    // The rhythmic sound of a centipede's footsteps
    if (!trains.empty()) {
        if (stepSoundTimer > 0) {
            stepSoundTimer--;
        } else {
            sound.play(SFX_STEP);
            int interval = static_cast<int>(std::round(24.0f / baseSpeed));
            if (interval < 7) interval = 7;
            if (isEnragedActive()) interval = std::max(6, interval - 3);
            stepSoundTimer = interval;
        }
    }

    // 1. Projectile Collision -> Spider / Flea / Scorpion / Centipede
    for (auto& b : player.getBullets()) {
        if (!b.active) continue;

        // Spider (300 / 600 / 900 pt)
        if (spider.active && std::fabs(b.x - spider.x) < 11.0f && std::fabs(b.y - spider.y) < 11.0f) {
            float distY = std::fabs(spider.y - player.getY());
            int pts = (distY < 32.0f) ? 900 : ((distY < 64.0f) ? 600 : 300);

            events.push_back({spider.x, spider.y, pts, C2D_Color32(255, 80, 230, 255), true, EnemyType::SPIDER});
            spider.active = false;
            spider.spawnTimer = bonusMode ? 45 : ((level > 4) ? 110 : (220 - level * 20));
            b.active = false;
            continue;
        }

        // Flea (2 hits in normal mode, 1 hit in bonus stage)
        if (flea.active && std::fabs(b.x - flea.x) < 10.0f && std::fabs(b.y - flea.y) < 10.0f) {
                        b.active = false;
            flea.hp--;
            if (!bonusMode && flea.hp == 1) {
                flea.vy *= 1.85f;
                sound.play(SFX_MUSHROOM);
                events.push_back({flea.x, flea.y, 10, C2D_Color32(120, 220, 255, 255), false, EnemyType::NONE});
            } else {
                events.push_back({flea.x, flea.y, 200, C2D_Color32(90, 210, 255, 255), true, EnemyType::FLEA});
                flea.active = false;
                flea.spawnTimer = bonusMode ? 22 : 110;
            }
            continue;
        }

        // Scorpion (1 hit -> 1000 points)
        if (scorpion.active && std::fabs(b.x - scorpion.x) < 12.0f && std::fabs(b.y - scorpion.y) < 10.0f) {
            b.active = false;
            events.push_back({scorpion.x, scorpion.y, 1000, C2D_Color32(255, 90, 240, 255), true, EnemyType::SCORPION});
            scorpion.active = false;
            scorpion.spawnTimer = 320 + (std::rand() % 220);
            continue;
        }

        // Centipede / Boss
        bool hitSomething = false;

            for (size_t tIdx = 0; tIdx < trains.size() && !hitSomething; tIdx++) {
            CentipedeTrain& tr = trains[tIdx];
            bool isFrenzy = (tr.style == WaveStyle::FRENZY || tr.hyperFrenzy);

            for (size_t sIdx = 0; sIdx < tr.segments.size(); sIdx++) {
                CentipedeSegment& seg = tr.segments[sIdx];
                if (std::fabs(b.x - seg.x) < 7.5f && std::fabs(b.y - seg.y) < 7.5f) {
                    b.active = false;
                    hitSomething = true;

                    seg.hp--;
                    seg.hitFlash = 5;

                    // Armored Boss segment still alive -> flash & spark without splitting yet
                    if (seg.hp > 0) {
                        sound.play(SFX_MUSHROOM);
                        events.push_back({seg.x, seg.y, 25, C2D_Color32(255, 245, 130, 255), false, EnemyType::NONE});
                        break;
                    }

                    int pts = seg.isHead ? (isFrenzy ? 300 : 100) : (isFrenzy ? 30 : 10);
                    u32 col = isFrenzy ? C2D_Color32(255, 90, 40, 255)
                                       : (seg.isHead ? C2D_Color32(255, 220, 40, 255) : C2D_Color32(60, 240, 90, 255));

                    bool trainDestroyed = (tr.segments.size() == 1);
                    events.push_back({seg.x, seg.y, pts, col, true, trainDestroyed ? EnemyType::CENTIPEDE : EnemyType::NONE});

                    if ((std::rand() % 100) < 65) {
                        int hitCol = pixelToCol(seg.x);
                        int hitRow = pixelToRow(seg.y);
                        float cellX = colCenterX(hitCol);
                        float cellY = rowCenterY(hitRow);

                        bool nearPlayer = (std::fabs(cellX - player.getX()) < 16.0f &&
                                           std::fabs(cellY - player.getY()) < 16.0f);

                        if (hitRow >= 1 && hitRow < Config::GRID_ROWS - 1 &&
                            !grid.isBlockedAtPixel(cellX, cellY) && !nearPlayer) {
                            grid.spawnAtPixel(cellX, cellY);
                        }
                    }

                    if (sIdx + 1 < tr.segments.size()) {
                        CentipedeTrain rearTrain;
                        rearTrain.dirX = tr.dirX;
                        rearTrain.dirY = tr.dirY;
                        rearTrain.turning = false;
                        rearTrain.justTurned = false;
                        rearTrain.poisonDiving = tr.poisonDiving;
                        rearTrain.inPlayerZone = tr.inPlayerZone;

                        rearTrain.targetY = tr.segments[sIdx + 1].y;
                        rearTrain.climbTopY = Config::PLAYER_MIN_Y - Config::TILE_SIZE + (std::rand() % 2) * Config::TILE_SIZE;
                        rearTrain.aiTimer = 60 + (std::rand() % 60);
                        rearTrain.style = tr.style;
                        rearTrain.isBoss = tr.isBoss;
                        rearTrain.hyperFrenzy = tr.hyperFrenzy;

                        float splitSpeed = tr.hyperFrenzy ? baseSpeed
                                        : (isFrenzy      ? (baseSpeed * 1.20f)
                                        : (tr.isBoss     ? (baseSpeed * 1.15f)
                                        : baseSpeed));

                        size_t followDelay = static_cast<size_t>(std::round(segmentSpacing / splitSpeed));
                        if (followDelay < 1) followDelay = 1;

                        for (size_t k = sIdx + 1; k < tr.segments.size(); k++) {
                            CentipedeSegment movedSeg = tr.segments[k];
                            movedSeg.isHead = (k == sIdx + 1);
                            rearTrain.segments.push_back(movedSeg);
                        }

                        for (size_t k = 0; k + 1 < rearTrain.segments.size(); k++) {
                            const auto& sA = rearTrain.segments[k];
                            const auto& sB = rearTrain.segments[k + 1];
                            for (size_t step = 0; step < followDelay; step++) {
                                float t = static_cast<float>(step) / static_cast<float>(followDelay);
                                float px = sA.x + (sB.x - sA.x) * t;
                                float py = sA.y + (sB.y - sA.y) * t;
                                rearTrain.path.push_back({px, py, sA.dirX, sA.angle});
                            }
                        }

                        const auto& lastSeg = rearTrain.segments.back();
                        for (size_t step = 0; step <= followDelay + 4; step++) {
                            float px = lastSeg.x - (lastSeg.dirX * static_cast<float>(step) * splitSpeed);
                            rearTrain.path.push_back({px, lastSeg.y, lastSeg.dirX, lastSeg.angle});
                        }

                        int rCol = pixelToCol(rearTrain.segments[0].x);
                        int rRow = pixelToRow(rearTrain.segments[0].y);
                        if (rRow >= Config::GRID_ROWS - 1) {
                            rearTrain.inPlayerZone = true;
                            rearTrain.dirY = -1;
                        }
                        int rMinRow = rearTrain.inPlayerZone ? PLAYER_MIN_ROW : rRow;
                        if (rearTrain.inPlayerZone && rRow <= PLAYER_MIN_ROW && rearTrain.dirY == -1) {
                            rearTrain.dirY = 1;
                        }

                        int rNextRow = rRow + rearTrain.dirY;
                        if (rNextRow >= rMinRow && rNextRow < Config::GRID_ROWS && !isGridCellBlocked(grid, rCol, rNextRow)) {
                            rearTrain.turning = true;
                            rearTrain.targetY = rowCenterY(rNextRow);
                            rearTrain.segments[0].angle = (rearTrain.dirY == 1) ? 1.570796f : -1.570796f;
                        } else {
                            int rBackCol = rCol - rearTrain.dirX;
                            if (rBackCol >= 0 && rBackCol < Config::GRID_COLS && !isGridCellBlocked(grid, rBackCol, rRow)) {
                                rearTrain.dirX = -rearTrain.dirX;
                                for (auto& seg : rearTrain.segments) {
                                    seg.dirX = rearTrain.dirX;
                                    seg.angle = 0.0f;
                                }
                            }
                            rearTrain.turning = false;
                            rearTrain.justTurned = true;
                        }

                        tr.segments.erase(tr.segments.begin() + sIdx, tr.segments.end());
                        if (tr.segments.empty()) {
                            trains.erase(trains.begin() + tIdx);
                        } else {
                            tr.segments[0].isHead = true;
                        }

                        trains.push_back(rearTrain);
                    } else {
                        tr.segments.erase(tr.segments.begin() + sIdx);
                        if (tr.segments.empty()) {
                            trains.erase(trains.begin() + tIdx);
                        } else {
                            tr.segments[0].isHead = true;
                        }
                    }
                    break;
                }
            }
        }
    }

    // 2. Updating each independent segment of a centipede
    for (size_t tIdx = 0; tIdx < trains.size(); tIdx++) {
        CentipedeTrain& tr = trains[tIdx];
        if (tr.segments.empty()) continue;

        bool isFrenzy = (tr.style == WaveStyle::FRENZY);
        float speedOffset = tr.isBoss ? 1.0f : ((tIdx % 3 == 0) ? 1.0f : ((tIdx % 3 == 1) ? 1.06f : 0.94f));
        float rawSpeed = tr.hyperFrenzy ? baseSpeed
                       : (tr.isBoss     ? (baseSpeed * 1.15f)
                       : (isFrenzy      ? (baseSpeed * 1.20f)
                                        : baseSpeed));

        float speed = rawSpeed * speedOffset;

        size_t followDelay = static_cast<size_t>(std::round(segmentSpacing / speed));
        if (followDelay < 1) followDelay = 1;

        CentipedeSegment& head = tr.segments[0];
        head.isHead = true;

        if (tr.aiTimer > 0) tr.aiTimer--;

        if (tr.poisonDiving) {
            int col = pixelToCol(head.x);
            float leftX  = colCenterX(std::max(0, col - 1));
            float rightX = colCenterX(std::min(Config::GRID_COLS - 1, col + 1));
            float targetX = (tr.dirX == 1) ? rightX : leftX;

            head.x += tr.dirX * (speed * 0.95f);
            if ((tr.dirX == 1 && head.x >= targetX) || (tr.dirX == -1 && head.x <= targetX)) {
                head.x = targetX;
                tr.dirX = -tr.dirX;
            }

            head.y += speed * 1.25f;
            tr.dirY = 1;
            tr.turning = false;

            if (head.y >= MAX_Y) {
                                head.y = MAX_Y;
                tr.poisonDiving = false;
                tr.inPlayerZone = true;
                tr.justTurned = true;
                tr.lastTurnRow = -1;
                tr.dirY = -1;
            }
        } else if (tr.turning) {
            int col = pixelToCol(head.x);
            float snappedX = colCenterX(col);

            if (std::fabs(snappedX - head.x) > 0.5f) {
                head.x += (snappedX > head.x) ? 0.8f : -0.8f;
            } else {
                head.x = snappedX;
            }

            head.y += tr.dirY * (speed * 0.90f);

            if ((tr.dirY == 1 && head.y >= tr.targetY) || (tr.dirY == -1 && head.y <= tr.targetY)) {
                int targetRow = pixelToRow(tr.targetY);
                head.x = snappedX;
                head.y = rowCenterY(targetRow);
                tr.turning = false;
                tr.justTurned = true;
                tr.lastTurnRow = -1;
                tr.dirX = -tr.dirX;

                if (targetRow >= Config::GRID_ROWS - 1) {
                    tr.inPlayerZone = true;
                }
            }
        } else {
            float alignedY = rowCenterY(pixelToRow(head.y));
            head.y = alignedY;

            int curRow = pixelToRow(alignedY);

            if (curRow >= Config::GRID_ROWS - 1) {
                tr.inPlayerZone = true;
            }

            float nextX = head.x + tr.dirX * speed;
            float frontX = nextX + tr.dirX * 6.5f;

            bool hitWall = (tr.dirX == -1 && nextX <= MIN_X) ||
                           (tr.dirX ==  1 && nextX >= MAX_X);
            bool hitMushroom = !hitWall && grid.isBlockedAtPixel(frontX, alignedY);

            if (hitMushroom && grid.isPoisonedAtPixel(frontX, alignedY) && alignedY < MAX_Y) {
                tr.poisonDiving = true;
                tr.lastTurnRow = -1;
            } else {
                bool hitPlayerZoneCeiling = (tr.inPlayerZone && curRow <= PLAYER_MIN_ROW && tr.dirY == -1);

                if (hitWall || hitMushroom || hitPlayerZoneCeiling) {
                    startSmartTurn(tr, head, grid, speed, true);
                } else {
                    head.x = nextX;
                    tr.justTurned = false;
                }
            }
        }

        if (head.x < MIN_X) {
            head.x = MIN_X;
            if (!tr.turning && !tr.poisonDiving) {
                tr.dirX = -1;
                startSmartTurn(tr, head, grid, speed, true);
            }
        } else if (head.x > MAX_X) {
            head.x = MAX_X;
            if (!tr.turning && !tr.poisonDiving) {
                tr.dirX = 1;
                startSmartTurn(tr, head, grid, speed, true);
            }
        }

        if (head.y < MIN_Y) {
            head.y = MIN_Y;
            tr.dirY = 1;
            tr.turning = false;
        } else if (head.y > MAX_Y) {
            head.y = MAX_Y;
            tr.dirY = -1;
            tr.turning = false;
            tr.poisonDiving = false;
        }
        head.dirX = tr.dirX;

        if (tr.poisonDiving) {
            head.angle = 1.570796f;
        } else if (tr.turning) {
            head.angle = (tr.dirY == 1) ? 1.570796f : -1.570796f;
        } else {
            head.angle = 0.0f;
        }

        tr.path.push_front({head.x, head.y, head.dirX, head.angle});
        size_t maxPath = tr.segments.size() * followDelay + 6;
        while (tr.path.size() > maxPath) {
            tr.path.pop_back();
        }

        for (size_t i = 1; i < tr.segments.size(); i++) {
            tr.segments[i].isHead = false;
            size_t idx = i * followDelay;
            if (idx < tr.path.size()) {
                tr.segments[i].x = tr.path[idx].x;
                tr.segments[i].y = tr.path[idx].y;
                tr.segments[i].dirX = tr.path[idx].dirX;
                tr.segments[i].angle = tr.path[idx].angle;
            }
        }

        for (const auto& seg : tr.segments) {
            if (!player.isInvulnerable() && std::fabs(seg.x - player.getX()) < 10.0f && std::fabs(seg.y - player.getY()) < 10.0f) {
                playerHit = true;
                return;
            }
        }
    }

    // Extra solitary heads on the sides (disabled during Boss waves so the Boss stays the star)
    bool anyClimbing = false;
    int singleHeadsCount = 0;
    for (const auto& tr : trains) {
        if (tr.dirY == -1) anyClimbing = true;
        if (tr.segments.size() == 1) singleHeadsCount++;
    }

    int maxExtraHeads = bonusMode ? 4 : 2;
    if (!isBossActive() && (bonusMode || anyClimbing) && singleHeadsCount < maxExtraHeads) {
        extraHeadTimer--;
        if (extraHeadTimer <= 0) {
            bool fromLeft = (std::rand() % 2 == 0);
            int spawnRow = bonusMode ? (1 + (std::rand() % 6)) : (PLAYER_MIN_ROW + (std::rand() % 3));
            float spawnX = fromLeft ? MIN_X : MAX_X;
            float spawnY = rowCenterY(spawnRow);

            bool spotOccupied = false;
            for (const auto& tr : trains) {
                for (const auto& seg : tr.segments) {
                    if (std::fabs(seg.x - spawnX) < 32.0f && std::fabs(seg.y - spawnY) < 16.0f) {
                        spotOccupied = true;
                        break;
                    }
                }
                if (spotOccupied) break;
            }

            if (!spotOccupied) {
                int dirX = fromLeft ? 1 : -1;
                float headSpeed = baseSpeed * (1.12f + (singleHeadsCount * 0.06f));

                WaveStyle waveStyle = WaveStyle::NORMAL;
                if (bonusMode || level % 5 == 0 || level == 9 || level == 10) waveStyle = WaveStyle::FRENZY;
                else if (level >= 6)                                           waveStyle = WaveStyle::THREE;
                else if (level >= 3)                                           waveStyle = WaveStyle::TWIN;

                spawnTrain(spawnX, spawnY, dirX, 1, headSpeed, waveStyle);
                trains.back().hyperFrenzy = (level == 9 || level == 10);
                trains.back().dirY = bonusMode ? 1 : -1;
                trains.back().inPlayerZone = !bonusMode;
                extraHeadTimer = bonusMode ? 55 : std::max(140, 260 - level * 12);
            } else {
                extraHeadTimer = 25;
            }
        }
    } else {
        extraHeadTimer = bonusMode ? 45 : 180;
    }

    // 3. Spider Update
    float spiderSpeed = 1.55f + (level - 1) * 0.14f;
    if (spiderSpeed > 2.75f) spiderSpeed = 2.75f;
    if (!bonusMode && (level >= 6 || isEnragedActive() || isBossActive())) {
        spiderSpeed *= 0.86f;
    }


    if (!spider.active) {
        spider.spawnTimer--;
        if (spider.spawnTimer <= 0) {
            spider.active = true;
            bool fromLeft = (std::rand() % 2 == 0);
            spider.travelDir = fromLeft ? 1 : -1;
            spider.x = fromLeft ? -8.0f : Config::TOP_WIDTH + 8.0f;
            spider.y = 128.0f + static_cast<float>(std::rand() % 32);
            spider.vx = spider.travelDir * spiderSpeed;
            spider.vy = (std::rand() % 2 == 0) ? (spiderSpeed * 1.15f) : -(spiderSpeed * 1.15f);
            spider.moveTimer = 18 + (std::rand() % 18);
            spider.soundTimer = 0;
            spider.bouncesLeft = 2 + (std::rand() % 3);
        }
    } else {
        if (spider.soundTimer > 0) {
            spider.soundTimer--;
        } else {
            sound.play(SFX_SPIDER);
            spider.soundTimer = 18;
        }

        if (spider.vx > 0.1f) spider.travelDir = 1;
        else if (spider.vx < -0.1f) spider.travelDir = -1;

        spider.moveTimer--;
        if (spider.moveTimer <= 0) {
            spider.moveTimer = 14 + (std::rand() % 22);
            bool goVertical = (std::rand() % 100) < 42;
            spider.vx = goVertical ? 0.0f : (spider.travelDir * spiderSpeed);
            if ((std::rand() % 100) < 65) {
                spider.vy = (spider.vy > 0.0f) ? -(spiderSpeed * 1.15f) : (spiderSpeed * 1.15f);
            }
        }

        spider.x += spider.vx;
        spider.y += spider.vy;

        if (spider.y < 112.0f) {
            spider.y = 112.0f;
            spider.vy = spiderSpeed * 1.15f;
        } else if (spider.y > 230.0f) {
            spider.y = 230.0f;
            spider.vy = -(spiderSpeed * 1.15f);
        }

        if (spider.travelDir == 1 && spider.x > Config::TOP_WIDTH - 8.0f) {
            if (spider.bouncesLeft > 0) {
                spider.bouncesLeft--;
                spider.x = Config::TOP_WIDTH - 8.0f;
                spider.travelDir = -1;
                spider.vx = -spiderSpeed;
            } else if (spider.x > Config::TOP_WIDTH + 12.0f) {
                spider.active = false;
                spider.spawnTimer = bonusMode ? 45 : ((level > 4) ? 100 : (200 - level * 20));
            }
        } else if (spider.travelDir == -1 && spider.x < 8.0f) {
            if (spider.bouncesLeft > 0) {
                spider.bouncesLeft--;
                spider.x = 8.0f;
                spider.travelDir = 1;
                spider.vx = spiderSpeed;
            } else if (spider.x < -12.0f) {
                spider.active = false;
                spider.spawnTimer = bonusMode ? 45 : ((level > 4) ? 100 : (200 - level * 20));
            }
        }

        if (spider.active) {
            if (grid.isBlockedAtPixel(spider.x, spider.y) && (std::rand() % 3 == 0)) {
                grid.clearAtPixel(spider.x, spider.y);
            }

            if (!player.isInvulnerable() && std::fabs(spider.x - player.getX()) < 11.0f && std::fabs(spider.y - player.getY()) < 10.0f) {
                spider.active = false;
                spider.spawnTimer = 160;
                playerHit = true;
                return;
            }
        }
    }

    // 4. Flea Update
    if (bonusMode || level >= 2) {
        if (!flea.active) {
            if (!scorpion.active) {
                if (flea.spawnTimer > 0) flea.spawnTimer--;
                if (flea.spawnTimer <= 0 && (bonusMode || grid.countInPlayerZone() < 5)) {
                    int col = std::rand() % Config::GRID_COLS;
                    flea.active = true;
                                        flea.x = colCenterX(col);
                    flea.y = -8.0f;
                    flea.vy = (bonusMode ? 2.85f : 2.35f) + std::min(level * 0.08f, 0.95f);
                    flea.hp = bonusMode ? 1 : 2;
                    flea.lastDropRow = -1;
                    sound.play(SFX_FLEA);
                }
            }
        } else {
            flea.y += flea.vy;

            if (!bonusMode && flea.hp == 2 && flea.y >= 16.0f && flea.y < (Config::GRID_ROWS - 1) * Config::TILE_SIZE) {
                int curRow = pixelToRow(flea.y);
                if (curRow < Config::GRID_ROWS - 1 && curRow != flea.lastDropRow) {
                    flea.lastDropRow = curRow;
                    float cellX = colCenterX(pixelToCol(flea.x));
                    float cellY = rowCenterY(curRow);

                    if (!grid.isBlockedAtPixel(cellX, cellY) && grid.countInPlayerZone() < 7) {
                        bool nearPlayer = (std::fabs(cellX - player.getX()) < 16.0f &&
                                           std::fabs(cellY - player.getY()) < 16.0f);

                        bool onCentipede = false;
                        for (const auto& tr : trains) {
                            for (const auto& seg : tr.segments) {
                                float marginX = seg.isHead ? 18.0f : 12.0f;
                                if (std::fabs(cellX - seg.x) < marginX && std::fabs(cellY - seg.y) < 12.0f) {
                                    onCentipede = true;
                                    break;
                                }
                            }
                            if (onCentipede) break;
                        }

                        if (!nearPlayer && !onCentipede && (std::rand() % 100) < 42) {
                            grid.spawnAtPixel(cellX, cellY);
                        }
                    }
                }
            }

            if (!player.isInvulnerable() && std::fabs(flea.x - player.getX()) < 10.0f && std::fabs(flea.y - player.getY()) < 10.0f) {
                flea.active = false;
                flea.spawnTimer = bonusMode ? 25 : 120;
                playerHit = true;
                return;
            }

            if (flea.y > Config::TOP_HEIGHT + 12.0f) {
                flea.active = false;
                flea.spawnTimer = bonusMode ? 20 : 70;
            }
        }
    }

    // 5. Scorpion Update
    if (level >= 4) {
        if (!scorpion.active) {
            if (!flea.active) {
                scorpion.spawnTimer--;
                if (scorpion.spawnTimer <= 0) {
                    scorpion.active = true;
                    bool fromLeft = (std::rand() % 2 == 0);
                    scorpion.dirX = fromLeft ? 1 : -1;
                    scorpion.x = fromLeft ? -10.0f : Config::TOP_WIDTH + 10.0f;
                    int row = 2 + (std::rand() % 8);
                    scorpion.y = rowCenterY(row);
                    float scorpSpeed = 2.05f + std::min(level * 0.09f, 1.15f);
                    scorpion.vx = scorpion.dirX * scorpSpeed;
                    sound.play(SFX_SCORPION);
                }
            }
        } else {
            scorpion.x += scorpion.vx;

            if (grid.isBlockedAtPixel(scorpion.x, scorpion.y)) {
                grid.poisonAtPixel(scorpion.x, scorpion.y);
            }

            float midX = scorpion.x - scorpion.vx * 0.5f;
            if (grid.isBlockedAtPixel(midX, scorpion.y)) {
                grid.poisonAtPixel(midX, scorpion.y);
            }

            if (!player.isInvulnerable() && std::fabs(scorpion.x - player.getX()) < 11.0f && std::fabs(scorpion.y - player.getY()) < 10.0f) {
                scorpion.active = false;
                scorpion.spawnTimer = 300;
                playerHit = true;
                return;
            }

            if ((scorpion.dirX == 1 && scorpion.x > Config::TOP_WIDTH + 14.0f) ||
                (scorpion.dirX == -1 && scorpion.x < -14.0f)) {
                scorpion.active = false;
                scorpion.spawnTimer = 260 + (std::rand() % 200);
            }
        }
    }
}

void EnemyManager::render(C2D_SpriteSheet sheet, int animTimer, float shakeX, float shakeY, float eyeOffset) const {
    if (!sheet) return;
    int frame = (animTimer / 5) % 2;

    for (const auto& tr : trains) {
        for (int i = static_cast<int>(tr.segments.size()) - 1; i >= 0; i--) {
            const auto& seg = tr.segments[i];
            int segFrame = ((animTimer / 5) + i) % 2;
            size_t idx = 0;

            if (tr.isBoss) {
                if (seg.isHead) {
                    // Dedicated yellow head for the Chroma Boss (stays yellow even after splitting)
                    idx = (segFrame == 0) ? sprites_chroma_head_0_idx : sprites_chroma_head_1_idx;
                } else {
                    // Alternating body colors: 0 = Green, 1 = Red, 2 = Fuchsia, 3 = Orange
                    switch (seg.colorSlot) {
                        case 1:
                            idx = (segFrame == 0) ? sprites_centipede_body_0_frenzy_idx : sprites_centipede_body_1_frenzy_idx;
                            break;
                        case 2:
                            idx = (segFrame == 0) ? sprites_centipede_body_0_twin_idx : sprites_centipede_body_1_twin_idx;
                            break;
                        case 3:
                            idx = (segFrame == 0) ? sprites_centipede_body_0_three_idx : sprites_centipede_body_1_three_idx;
                            break;
                        default:
                            idx = (segFrame == 0) ? sprites_centipede_body_0_idx : sprites_centipede_body_1_idx;
                            break;
                    }
                }
            }
            else if (seg.isHead) {
                switch (tr.style) {
                    case WaveStyle::FRENZY:
                        idx = (segFrame == 0) ? sprites_centipede_head_0_frenzy_idx : sprites_centipede_head_1_frenzy_idx;
                        break;
                    case WaveStyle::THREE:
                        idx = (segFrame == 0) ? sprites_centipede_head_0_three_idx : sprites_centipede_head_1_three_idx;
                        break;
                    case WaveStyle::TWIN:
                        idx = (segFrame == 0) ? sprites_centipede_head_0_twin_idx : sprites_centipede_head_1_twin_idx;
                        break;
                    default:
                        idx = (segFrame == 0) ? sprites_centipede_head_0_idx : sprites_centipede_head_1_idx;
                        break;
                }
            } else {
                switch (tr.style) {
                    case WaveStyle::FRENZY:
                        idx = (segFrame == 0) ? sprites_centipede_body_0_frenzy_idx : sprites_centipede_body_1_frenzy_idx;
                        break;
                    case WaveStyle::THREE:
                        idx = (segFrame == 0) ? sprites_centipede_body_0_three_idx : sprites_centipede_body_1_three_idx;
                        break;
                    case WaveStyle::TWIN:
                        idx = (segFrame == 0) ? sprites_centipede_body_0_twin_idx : sprites_centipede_body_1_twin_idx;
                        break;
                    default:
                        idx = (segFrame == 0) ? sprites_centipede_body_0_idx : sprites_centipede_body_1_idx;
                        break;
                }
            }

            float depth = seg.isHead ? -0.25f : -0.45f;
            C2D_Sprite spr;
            C2D_SpriteFromSheet(&spr, sheet, idx);
            C2D_SpriteSetCenter(&spr, 0.5f, 0.5f);
            C2D_SpriteSetPos(&spr, seg.x + shakeX + eyeOffset * depth, seg.y + shakeY);

            float drawAngle = (seg.dirX == -1) ? -seg.angle : seg.angle;
            C2D_SpriteSetScale(&spr, static_cast<float>(seg.dirX), 1.0f);
            C2D_SpriteSetRotation(&spr, drawAngle);

            if (seg.hitFlash > 0 && (seg.hitFlash % 2 == 1)) {
                C2D_ImageTint flashTint;
                C2D_PlainImageTint(&flashTint, C2D_Color32(255, 255, 255, 255), 0.75f);
                C2D_DrawSpriteTinted(&spr, &flashTint);
            } else {
                drawBrightSprite(&spr);
            }
        }
    }

    if (spider.active) {
        size_t spiderIdx = (frame == 0) ? sprites_spider_0_idx : sprites_spider_1_idx;
        C2D_Sprite sSpr;
        C2D_SpriteFromSheet(&sSpr, sheet, spiderIdx);
        C2D_SpriteSetCenter(&sSpr, 0.5f, 0.5f);
        C2D_SpriteSetPos(&sSpr, spider.x + shakeX - eyeOffset * 0.35f, spider.y + shakeY);
        drawBrightSprite(&sSpr);
    }

    if (flea.active) {
        int fleaFrame = (animTimer / 3) % 2;
        size_t fleaIdx = (fleaFrame == 0) ? sprites_flea_0_idx : sprites_flea_1_idx;
        C2D_Sprite fSpr;
        C2D_SpriteFromSheet(&fSpr, sheet, fleaIdx);
        C2D_SpriteSetCenter(&fSpr, 0.5f, 0.5f);
        C2D_SpriteSetPos(&fSpr, flea.x + shakeX - eyeOffset * 0.20f, flea.y + shakeY);
        drawBrightSprite(&fSpr);
    }

    if (scorpion.active) {
        size_t scorpIdx = (frame == 0) ? sprites_scorpion_0_idx : sprites_scorpion_1_idx;
        C2D_Sprite scSpr;
        C2D_SpriteFromSheet(&scSpr, sheet, scorpIdx);
        C2D_SpriteSetCenter(&scSpr, 0.5f, 0.5f);
        C2D_SpriteSetPos(&scSpr, scorpion.x + shakeX - eyeOffset * 0.50f, scorpion.y + shakeY);
        C2D_SpriteSetScale(&scSpr, static_cast<float>(scorpion.dirX), 1.0f);
        drawBrightSprite(&scSpr);
    }
}