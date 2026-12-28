#include "input/menu.h"
#include "input/menu_assets.h"
#include "graphics/renderer.h"
#include "core/math.h"

// Both layers use the same quadratic slide and clamp its endpoints exactly.
static __forceinline float SlideDistance(unsigned char opacity) {
    int remaining = 255 - opacity;
    if (remaining <= 0) {
        return 0.0f;
    } else if (remaining >= 255) {
        return 1.0f;
    }
    return Square(remaining / 255.0f);
}

void DrawMenuDoors(unsigned char opacity) {
    float slide = SlideDistance(opacity);
    g_MenuDoors[0].SetColor(0xff808080);
    g_MenuDoors[1].SetColor(0xff808080);
    g_MenuDoors[0].Draw(-slide * 400.0f, 0.0f);
    g_MenuDoors[1].Draw(640.0f + slide * 400.0f, 0.0f);
}

void DrawMenuGears(unsigned char opacity) {
    float slide = SlideDistance(opacity);
    g_Renderer.SetFilterMode(kFilterLinear);
    g_UpperGears.Draw(0.0f, -slide * 128.0f);
    g_LowerGears.Draw(0.0f, slide * 128.0f);
    g_Renderer.SetFilterMode(kFilterPoint);
}
