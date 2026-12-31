#include <3ds.h>
#include <citro2d.h>
#include "Game.hpp"

namespace {
    aptHookCookie hookCookie;

    void onAptEvent(APT_HookType hook, void* param) {
        if (hook == APTHOOK_ONSUSPEND || hook == APTHOOK_ONSLEEP) {
            Game* game = static_cast<Game*>(param);
            if (game) {
                game->forcePause();
            }
        }
    }
}

int main(int argc, char* argv[]) {
    gfxInitDefault();
    gfxSet3D(true); // Enable stereoscopic 3D output on the top screen
    romfsInit();
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(16384);
    C2D_Prepare();

    C3D_RenderTarget* topLeft  = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    C3D_RenderTarget* topRight = C2D_CreateScreenTarget(GFX_TOP, GFX_RIGHT);
    C3D_RenderTarget* bottom   = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);

    Game game;
    game.init();

    aptHook(&hookCookie, onAptEvent, &game);

    constexpr double STEP_MS = 1000.0 / 60.0; // Fixed 60 Hz logic step (16.6667 ms)
    u64 prevTimeMs = osGetTime();
    double accumulatorMs = 0.0;

    while (aptMainLoop()) {
        u64 nowMs = osGetTime();
        double deltaMs = static_cast<double>(nowMs - prevTimeMs);
        prevTimeMs = nowMs;

        // Clamp delta after sleep, pause, or Swkbd so logic never jumps ahead
        if (deltaMs < 0.0) deltaMs = 0.0;
        if (deltaMs > 50.0) deltaMs = 50.0;
        accumulatorMs += deltaMs;

        hidScanInput();
        u32 kDown = hidKeysDown();
        u32 kHeld = hidKeysHeld();

        if (kDown & KEY_SELECT) {
            break;
        }

        // Always run at least 1 update per frame on fast systems, and catch up on real 3DS if 3D slider drops a frame
        if (accumulatorMs < STEP_MS) {
            accumulatorMs = 0.0;
            game.update(kDown, kHeld);
        } else {
            int steps = 0;
            while (accumulatorMs >= STEP_MS && steps < 3) {
                game.update(steps == 0 ? kDown : 0, kHeld);
                accumulatorMs -= STEP_MS;
                steps++;
            }
        }

        float slider = osGet3DSliderState(); // 0.0f (3D off) -> 1.0f (3D max)

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);

        // Left eye (if slider == 0, eyeOffset = 0, and rendering in classic 2D)
        C2D_TargetClear(topLeft, C2D_Color32(0, 0, 0, 255));
        C2D_SceneBegin(topLeft);
        game.renderTop(-slider);

        // Right eye (rendered only when the 3D slider is active to conserve GPU resources)
        if (slider > 0.0f) {
            C2D_TargetClear(topRight, C2D_Color32(0, 0, 0, 255));
            C2D_SceneBegin(topRight);
            game.renderTop(slider);
        }

        // Bottom screen (still 2D)
        C2D_TargetClear(bottom, C2D_Color32(15, 15, 25, 255));
        C2D_SceneBegin(bottom);
        game.renderBottom();

        C3D_FrameEnd(0);
    }

    aptUnhook(&hookCookie);
    game.cleanup();
    C2D_Fini();
    C3D_Fini();
    romfsExit();
    gfxExit();

    return 0;
}