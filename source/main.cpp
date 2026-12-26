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
    gfxSet3D(true); // Abilita l'uscita 3D stereoscopica sullo schermo superiore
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

    while (aptMainLoop()) {
        hidScanInput();
        u32 kDown = hidKeysDown();
        u32 kHeld = hidKeysHeld();

        if (kDown & KEY_SELECT) {
            break;
        }

        game.update(kDown, kHeld);

        float slider = osGet3DSliderState(); // 0.0f (3D spento) -> 1.0f (3D massimo)

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);

        // Occhio sinistro (se slider == 0, eyeOffset = 0 e disegna in 2D classico)
        C2D_TargetClear(topLeft, C2D_Color32(0, 0, 0, 255));
        C2D_SceneBegin(topLeft);
        game.renderTop(-slider);

        // Occhio destro (renderizzato solo quando lo slider 3D è attivo per risparmiare GPU)
        if (slider > 0.0f) {
            C2D_TargetClear(topRight, C2D_Color32(0, 0, 0, 255));
            C2D_SceneBegin(topRight);
            game.renderTop(slider);
        }

        // Schermo inferiore (sempre 2D)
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