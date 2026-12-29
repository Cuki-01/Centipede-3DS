#include "MushroomGrid.hpp"
#include "sprites.h"
#include <cstdlib>

void MushroomGrid::init(int level) {
    if (level == 1) {
        for (int r = 0; r < Config::GRID_ROWS; r++) {
            for (int c = 0; c < Config::GRID_COLS; c++) {
                grid[r][c] = 0;
                poisoned[r][c] = false;
            }
        }
        for (int i = 0; i < 28; i++) {
            int c = std::rand() % Config::GRID_COLS;
            int r = 1 + (std::rand() % (Config::GRID_ROWS - 2));
            grid[r][c] = 4;
        }
    }
}

void MushroomGrid::clearAll() {
    for (int r = 0; r < Config::GRID_ROWS; r++) {
        for (int c = 0; c < Config::GRID_COLS; c++) {
            grid[r][c] = 0;
            poisoned[r][c] = false;
        }
    }
}

void MushroomGrid::saveState() {
    for (int r = 0; r < Config::GRID_ROWS; r++) {
        for (int c = 0; c < Config::GRID_COLS; c++) {
            savedGrid[r][c] = grid[r][c];
            savedPoisoned[r][c] = poisoned[r][c];
        }
    }
}

void MushroomGrid::restoreState() {
    for (int r = 0; r < Config::GRID_ROWS; r++) {
        for (int c = 0; c < Config::GRID_COLS; c++) {
            grid[r][c] = savedGrid[r][c];
            poisoned[r][c] = savedPoisoned[r][c];
        }
    }
}

void MushroomGrid::spawnAtPixel(float px, float py) {
    int c = static_cast<int>(px / Config::TILE_SIZE);
    int r = static_cast<int>(py / Config::TILE_SIZE);
    if (c >= 0 && c < Config::GRID_COLS && r >= 0 && r < Config::GRID_ROWS - 1) {
        grid[r][c] = 4;
        poisoned[r][c] = false;
    }
}

bool MushroomGrid::isBlockedAtPixel(float px, float py) const {
    int c = static_cast<int>(px / Config::TILE_SIZE);
    int r = static_cast<int>(py / Config::TILE_SIZE);
    if (c < 0 || c >= Config::GRID_COLS || r < 0 || r >= Config::GRID_ROWS) return false;
    return grid[r][c] > 0;
}

bool MushroomGrid::isPoisonedAtPixel(float px, float py) const {
    int c = static_cast<int>(px / Config::TILE_SIZE);
    int r = static_cast<int>(py / Config::TILE_SIZE);
    if (c < 0 || c >= Config::GRID_COLS || r < 0 || r >= Config::GRID_ROWS) return false;
    return grid[r][c] > 0 && poisoned[r][c];
}

void MushroomGrid::poisonAtPixel(float px, float py) {
    int c = static_cast<int>(px / Config::TILE_SIZE);
    int r = static_cast<int>(py / Config::TILE_SIZE);
    if (c >= 0 && c < Config::GRID_COLS && r >= 0 && r < Config::GRID_ROWS && grid[r][c] > 0) {
        poisoned[r][c] = true;
    }
}

int MushroomGrid::countInPlayerZone() const {
    int startRow = static_cast<int>(Config::PLAYER_MIN_Y / Config::TILE_SIZE) - 1;
    int count = 0;
    for (int r = startRow; r < Config::GRID_ROWS; r++) {
        for (int c = 0; c < Config::GRID_COLS; c++) {
            if (grid[r][c] > 0) count++;
        }
    }
    return count;
}

bool MushroomGrid::hitAtPixel(float px, float py, bool& destroyed) {
    destroyed = false;
    int c = static_cast<int>(px / Config::TILE_SIZE);
    int r = static_cast<int>(py / Config::TILE_SIZE);
    if (c >= 0 && c < Config::GRID_COLS && r >= 0 && r < Config::GRID_ROWS && grid[r][c] > 0) {
        grid[r][c]--;
        if (grid[r][c] == 0) {
            destroyed = true;
            poisoned[r][c] = false;
        }
        return true;
    }
    return false;
}

void MushroomGrid::clearAtPixel(float px, float py) {
    int c = static_cast<int>(px / Config::TILE_SIZE);
    int r = static_cast<int>(py / Config::TILE_SIZE);
    if (c >= 0 && c < Config::GRID_COLS && r >= 0 && r < Config::GRID_ROWS) {
        grid[r][c] = 0;
        poisoned[r][c] = false;
    }
}

int MushroomGrid::repairAll() {
    int bonus = 0;
    int count = 0;

    for (int r = 0; r < Config::GRID_ROWS; r++) {
        for (int c = 0; c < Config::GRID_COLS; c++) {
            if (grid[r][c] > 0) {
                count++;
                if (grid[r][c] < 4 || poisoned[r][c]) {
                    grid[r][c] = 4;
                    poisoned[r][c] = false;
                    bonus += 5;
                }
            }
        }
    }

    while (count < 22) {
        int c = std::rand() % Config::GRID_COLS;
        int r = 1 + (std::rand() % (Config::GRID_ROWS - 2));
        if (grid[r][c] == 0) {
            grid[r][c] = 4;
            poisoned[r][c] = false;
            count++;
        }
    }

    return bonus;
}

void MushroomGrid::render(C2D_SpriteSheet sheet, float shakeX, float shakeY) const {
    if (!sheet) return;

    C2D_ImageTint poisonTint;
    C2D_PlainImageTint(&poisonTint, C2D_Color32(195, 145, 255, 255), 0.65f);


    for (int r = 0; r < Config::GRID_ROWS; r++) {
        for (int c = 0; c < Config::GRID_COLS; c++) {
            int hp = grid[r][c];
            if (hp > 0) {
                size_t idx = sprites_mushroom_1_idx + (hp - 1);
                C2D_Sprite spr;
                C2D_SpriteFromSheet(&spr, sheet, idx);
                C2D_SpriteSetCenter(&spr, 0.5f, 0.5f);
                C2D_SpriteSetPos(&spr, c * Config::TILE_SIZE + 8.0f + shakeX, r * Config::TILE_SIZE + 8.0f + shakeY);
                if (poisoned[r][c]) {
                    C2D_DrawSpriteTinted(&spr, &poisonTint);
                } else {
                    C2D_DrawSprite(&spr);
                }
            }
        }
    }
}