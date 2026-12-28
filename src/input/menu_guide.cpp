#include "input/menu_guide.h"
#include "graphics/renderer.h"
#include <windows.h>

MenuGuide::MenuGuide() {
    texture = 0;
    visible = false;
}

MenuGuide::~MenuGuide() {
    if (texture) {
        g_TextureManager.Release(texture);
    }
}

void MenuGuide::Load(int id) {
    char path[MAX_PATH];
    wsprintfA(path, "data/guide/%02d.bmp", id);
    unsigned w, h;
    texture = g_TextureManager.Load(path, &w, &h);
    sprite.SetTexture(texture, 0, 0, w, h);
    width = static_cast<float>(w);
    x = 0.0f;
    alpha = 0;
    visible = false;
}

void MenuGuide::Update() {
    if (visible) {
        if (alpha < 255) {
            SetAlpha(alpha + 15);
        }
    } else if (alpha) {
        SetAlpha(alpha - 15);
    }
}

void MenuGuide::Draw() {
    if (alpha) {
        g_Renderer.SetFilterMode(kFilterLinear);
        sprite.Draw(0.0f, 464.0f);
        g_Renderer.SetFilterMode(kFilterPoint);
    }
}
