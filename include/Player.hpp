#pragma once
#include <3ds.h>
#include <citro2d.h>
#include <vector>
#include "MushroomGrid.hpp"
#include "SoundManager.hpp"

struct Bullet {
    float x, y;
    bool active;
};

class Player {
public:
    void reset();
    void update(u32 kDown, u32 kHeld, const MushroomGrid& grid, bool& missedShot, SoundManager& sound);
    void render(C2D_SpriteSheet sheet, int animTimer, float shakeX = 0.0f, float shakeY = 0.0f, float eyeOffset = 0.0f) const;
    
    float getX() const { return x; }
    float getY() const { return y; }
    bool isInvulnerable() const { return invulnTimer > 0; }

    void activateDoubleShot(int frames = 480) { doubleShotTimer = frames; }
    void activateShield() { hasShield = true; }
    bool isDoubleShotActive() const { return doubleShotTimer > 0; }
    bool isShieldActive() const { return hasShield; }
    bool consumeShield();

    std::vector<Bullet>& getBullets() { return bullets; }

private:
    float x = 200.0f;
    float y = 216.0f;
    int invulnTimer = 0;
    int fireCooldown = 0;

    int doubleShotTimer = 0;
    bool hasShield = false;
    bool touchActive = false;
    u16 lastTouchX = 0;
    u16 lastTouchY = 0;

    std::vector<Bullet> bullets;
};