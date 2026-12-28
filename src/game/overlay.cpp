#include "game/overlay.h"
#include "battle/screen_fade.h"
#include "graphics/renderer.h"
#include "input/menu.h"

bool DrawOverlays() {
    if (g_ScreenFade.alpha > 0.0f) {
        if (!g_Renderer.BeginScene()) {
            return false;
        }
        const unsigned long alpha = static_cast<unsigned long>(
            (g_ScreenFade.color >> 24) * g_ScreenFade.alpha);
        g_Renderer.DrawRect(0.0f, 0.0f, 640.0f, 480.0f,
                            (g_ScreenFade.color & 0x00ffffff) | (alpha << 24), true);
        g_Renderer.EndScene();
    }
    if (!DrawMenuOverlay()) {
        return false;
    }
    return true;
}
