#pragma once
#include <citro2d.h>

namespace Config {
    constexpr float TOP_WIDTH  = 400.0f;
    constexpr float TOP_HEIGHT = 240.0f;
    constexpr float BOT_WIDTH  = 320.0f;
    constexpr float BOT_HEIGHT = 240.0f;

    constexpr float TILE_SIZE  = 16.0f;
    constexpr int GRID_COLS    = 25; // 400 / 16
    constexpr int GRID_ROWS    = 15; // 240 / 16

    constexpr float PLAYER_MIN_Y  = 176.0f;
    constexpr float PLAYER_MAX_Y  = 232.0f;
    constexpr float PLAYER_SPEED  = 2.6f;
    constexpr float BULLET_SPEED  = 9.5f;
}

// Helper globale per schiarire gli sprite sugli schermi LCD del 3DS (specialmente in 3D)
inline void drawBrightSprite(C2D_Sprite* spr, float boost = 0.0f) {
    if (boost <= 0.0f) {
        C2D_DrawSprite(spr);
        return;
    }
    C2D_ImageTint tint;
    C2D_PlainImageTint(&tint, C2D_Color32(255, 255, 255, 255), boost);
    C2D_DrawSpriteTinted(spr, &tint);
}