#include "Player.hpp"
#include "Config.hpp"
#include "sprites.h"
#include <algorithm>

void Player::reset() {
    x = 200.0f;
    y = 232.0f;
    invulnTimer = 90;
    fireCooldown = 0;
    doubleShotTimer = 0;
    hasShield = false;
    touchActive = false;
    bullets.clear();
}

bool Player::consumeShield() {
    if (hasShield) {
        hasShield = false;
        invulnTimer = 60;
        return true;
    }
    return false;
}

void Player::update(u32 kDown, u32 kHeld, const MushroomGrid& grid, bool& missedShot, SoundManager& sound) {
    missedShot = false;
    if (invulnTimer > 0) invulnTimer--;
    if (doubleShotTimer > 0) doubleShotTimer--;
    if (fireCooldown > 0) fireCooldown--;

    circlePosition pos;
    hidCircleRead(&pos);

    float nextX = x;
    float nextY = y;

    // 1. Movimento Circle Pad + D-Pad
    if ((kHeld & KEY_LEFT) || pos.dx < -30)  nextX -= Config::PLAYER_SPEED;
    if ((kHeld & KEY_RIGHT) || pos.dx > 30)  nextX += Config::PLAYER_SPEED;
    if ((kHeld & KEY_UP) || pos.dy > 30)     nextY -= Config::PLAYER_SPEED;
    if ((kHeld & KEY_DOWN) || pos.dy < -30)  nextY += Config::PLAYER_SPEED;

    // 2. Movimento Touch Screen relativo (stile Trackball, con limite di velocità per frame)
    if (kHeld & KEY_TOUCH) {
        touchPosition touch;
        hidTouchRead(&touch);
        if (!touchActive) {
            touchActive = true;
            lastTouchX = touch.px;
            lastTouchY = touch.py;
        } else {
            float dx = static_cast<float>(touch.px - lastTouchX) * 1.45f;
            float dy = static_cast<float>(touch.py - lastTouchY) * 1.45f;
            dx = std::max(-6.5f, std::min(6.5f, dx));
            dy = std::max(-6.5f, std::min(6.5f, dy));
            nextX += dx;
            nextY += dy;
            lastTouchX = touch.px;
            lastTouchY = touch.py;
        }
    } else {
        touchActive = false;
    }

    if (nextX < 8.0f) nextX = 8.0f;
    if (nextX > Config::TOP_WIDTH - 8.0f) nextX = Config::TOP_WIDTH - 8.0f;
    if (nextY < Config::PLAYER_MIN_Y) nextY = Config::PLAYER_MIN_Y;
    if (nextY > Config::PLAYER_MAX_Y) nextY = Config::PLAYER_MAX_Y;

    if (!grid.isBlockedAtPixel(nextX - 5.0f, y) && !grid.isBlockedAtPixel(nextX + 5.0f, y)) {
        x = nextX;
    }
    if (!grid.isBlockedAtPixel(x, nextY - 5.0f) && !grid.isBlockedAtPixel(x, nextY + 5.0f)) {
        y = nextY;
    }

    // 3. Rimozione immediata proiettili già disattivati (evita ritardi di 1 frame sullo sparo)
    for (int i = static_cast<int>(bullets.size()) - 1; i >= 0; i--) {
        if (!bullets[i].active) {
            bullets.erase(bullets.begin() + i);
        }
    }

    // 4. Sparo con Autofire (premendo o tenendo premuto A / B / R)
    bool firePressed = (kDown & (KEY_A | KEY_B | KEY_R)) != 0;
    bool fireHeld    = (kHeld & (KEY_A | KEY_B | KEY_R)) != 0;
    bool canFire     = firePressed || (fireHeld && fireCooldown == 0);

        if (canFire && ((doubleShotTimer > 0 && bullets.size() <= 1) || bullets.empty())) {
        if (doubleShotTimer > 0) {
            float leftX  = std::max(6.0f, x - 5.0f);
            float rightX = std::min(Config::TOP_WIDTH - 6.0f, x + 5.0f);
            bullets.push_back({leftX, y - 6.0f, true});
            bullets.push_back({rightX, y - 6.0f, true});
            fireCooldown = 8;
        } else {
            bullets.push_back({x, y - 6.0f, true});
            fireCooldown = 10;
        }
        sound.play(SFX_SHOOT);
    }

    // 5. Avanzamento proiettili
    for (int i = static_cast<int>(bullets.size()) - 1; i >= 0; i--) {
        bullets[i].y -= Config::BULLET_SPEED;
        if (bullets[i].y < 0.0f) {
            bullets.erase(bullets.begin() + i);
            missedShot = true;
        }
    }
}

void Player::render(C2D_SpriteSheet sheet, int animTimer, float shakeX, float shakeY, float eyeOffset) const {
    if (!sheet) return;

        float bullet3D = shakeX + eyeOffset * 1.2f; // I proiettili escono leggermente in rilievo
        float player3D = shakeX;                    // Giocatore sul piano neutro dello schermo (nitido)

    for (const auto& b : bullets) {
        if (!b.active) continue;
        C2D_Sprite bSpr;
        C2D_SpriteFromSheet(&bSpr, sheet, sprites_bullet_idx);
        C2D_SpriteSetCenter(&bSpr, 0.5f, 0.5f);
        C2D_SpriteSetPos(&bSpr, b.x + bullet3D, b.y + shakeY);
        C2D_DrawSprite(&bSpr);
    }

    if (invulnTimer == 0 || (invulnTimer / 4) % 2 == 0) {
        C2D_Sprite pSpr;
        C2D_SpriteFromSheet(&pSpr, sheet, sprites_player_idx);
        C2D_SpriteSetCenter(&pSpr, 0.5f, 0.5f);
        C2D_SpriteSetPos(&pSpr, x + player3D, y + shakeY);
        C2D_DrawSprite(&pSpr);

        if (hasShield) {
            u8 pulse = static_cast<u8>(140 + ((animTimer * 8) % 100));
            u32 shieldCol = C2D_Color32(80, 220, 255, pulse);
            float sx = x + player3D;
            float sy = y + shakeY;
            C2D_DrawRectSolid(sx - 10.0f, sy - 10.0f, 0.6f, 20.0f, 1.5f, shieldCol);
            C2D_DrawRectSolid(sx - 10.0f, sy + 8.5f, 0.6f, 20.0f, 1.5f, shieldCol);
            C2D_DrawRectSolid(sx - 10.0f, sy - 10.0f, 0.6f, 1.5f, 20.0f, shieldCol);
            C2D_DrawRectSolid(sx + 8.5f, sy - 10.0f, 0.6f, 1.5f, 20.0f, shieldCol);
        }
    }
}