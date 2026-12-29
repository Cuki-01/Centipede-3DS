#pragma once
#include <3ds.h>
#include <citro2d.h>

namespace ArcadeFont {
    // Draws an 8x8 pixel-art-style string with an automatic black shadow
    // scale: 1.0f = 8x8 px (sharp), 1.5f = 12x12 px, 2.0f = 16x16 px
    void drawText(const char* str, float x, float y, float scale, u32 color, bool center = false, bool rightAlign = false, float depth = 0.50f);
}