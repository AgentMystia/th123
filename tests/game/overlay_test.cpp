#include "game/overlay.h"
#include "battle/screen_fade.h"
#include "graphics/renderer.h"
#include "input/menu.h"

#include <assert.h>

ScreenFade g_ScreenFade;
CRenderer g_Renderer;

// Record the renderer boundary so the test also detects failure to end a scene.
static bool can_begin;
static bool menu_result;
static int begins;
static int rectangles;
static int ends;
static int menus;
static D3DCOLOR color;

void CRenderer::OnDeviceLost() {}
void CRenderer::OnDeviceReset() {}

bool CRenderer::BeginScene() {
    assert(begins == 0 && menus == 0);
    ++begins;
    return can_begin;
}

void CRenderer::DrawRect(float left, float top, float right, float bottom,
                         D3DCOLOR value, bool filled) {
    assert(begins == 1 && can_begin && rectangles == 0 && ends == 0);
    assert(left == 0 && top == 0 && right == 640 && bottom == 480);
    assert(filled);
    ++rectangles;
    color = value;
}

void CRenderer::EndScene() {
    assert(rectangles == 1 && ends == 0);
    ++ends;
}

bool DrawMenuOverlay() {
    assert(ends == begins && menus == 0);
    ++menus;
    return menu_result;
}

static void CheckFade(float alpha, bool begin_ok, bool menu_ok, D3DCOLOR expected) {
    g_ScreenFade.alpha = alpha;
    g_ScreenFade.color = 0xff123456;
    can_begin = begin_ok;
    menu_result = menu_ok;
    begins = rectangles = ends = menus = 0;
    color = 0;
    bool scene = alpha > 0 && begin_ok;
    bool menu = alpha <= 0 || begin_ok;
    assert(DrawOverlays() == (menu && menu_ok));
    assert(begins == int(alpha > 0) && rectangles == int(scene) && ends == int(scene));
    assert(menus == int(menu) && color == expected);
}

int main() {
    CheckFade(0.0f, false, true, 0);
    CheckFade(-1.0f, true, false, 0);
    CheckFade(0.5f, false, true, 0);
    CheckFade(0.5f, true, true, 0x7f123456);
    CheckFade(1.0f, true, false, 0xff123456);
    return 0;
}
