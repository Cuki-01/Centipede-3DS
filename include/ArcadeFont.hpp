#pragma once
#include <3ds.h>
#include <citro2d.h>

namespace ArcadeFont {
    // Disegna una stringa in stile pixel-art 8x8 con ombra nera automatica
    // scale: 1.0f = 8x8 px (nitido), 1.5f = 12x12 px, 2.0f = 16x16 px
    void drawText(const char* str, float x, float y, float scale, u32 color, bool center = false, bool rightAlign = false, float depth = 0.50f);
}