#include "battle/screen_fade.h"

void FadeIn(unsigned long color, int frames) {
    if (frames > 0) {
        g_ScreenFade.speed = -1.0f / frames;
    } else {
        g_ScreenFade.alpha = 0;
        g_ScreenFade.speed = 0;
    }
    g_ScreenFade.color = color;
}

void FadeOut(unsigned long color, int frames) {
    if (frames > 0) {
        g_ScreenFade.speed = 1.0f / frames;
    } else {
        g_ScreenFade.alpha = 1;
        g_ScreenFade.speed = 0;
    }
    g_ScreenFade.color = color;
}

bool IsFadingOut() {
    return g_ScreenFade.speed > 0;
}
