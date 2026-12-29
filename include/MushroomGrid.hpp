#pragma once
#include <3ds.h>
#include <citro2d.h>
#include "Config.hpp"

class MushroomGrid {
public:
    void init(int level);
    void clearAll();
    void saveState();
    void restoreState();
    void spawnAtPixel(float px, float py);
    bool isBlockedAtPixel(float px, float py) const;
    bool isPoisonedAtPixel(float px, float py) const;
    void poisonAtPixel(float px, float py);
    int countInPlayerZone() const;
    bool hitAtPixel(float px, float py, bool& destroyed);
    void clearAtPixel(float px, float py);
    int repairAll();
    void render(C2D_SpriteSheet sheet, float shakeX = 0.0f, float shakeY = 0.0f) const;

private:
    int grid[Config::GRID_ROWS][Config::GRID_COLS] = {};
    bool poisoned[Config::GRID_ROWS][Config::GRID_COLS] = {};
    int savedGrid[Config::GRID_ROWS][Config::GRID_COLS] = {};
    bool savedPoisoned[Config::GRID_ROWS][Config::GRID_COLS] = {};
};