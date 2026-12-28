#include "input/controls.h"
#include "input/menu.h"
#include "battle/screen_fade.h"

void UpdateInput() {
    g_Keyboard.Update();
    g_KeyboardInput.Update();
    for (size_t i = 0; i < g_Gamepads.size(); ++i) {
        g_Gamepads[i].Update();
    }
    g_MenuInput.Update();

    if (g_ScreenFade.speed != 0.0f) {
        g_ScreenFade.alpha += g_ScreenFade.speed;
        if (g_ScreenFade.alpha > 1.0f) {
            g_ScreenFade.alpha = 1.0f;
            g_ScreenFade.speed = 0.0f;
        } else if (g_ScreenFade.alpha < 0.0f) {
            g_ScreenFade.alpha = 0.0f;
            g_ScreenFade.speed = 0.0f;
        }
    }
    UpdateMenus();
}
