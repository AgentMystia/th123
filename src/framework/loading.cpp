#include "framework/scenes.h"

#include "game/scene.h"
#include "graphics/renderer.h"
#include "input/controls.h"

CLogo::CLogo() {
    texture = g_TextureManager.Load("data/scene/logo/0000.bmp", 0, 0);
    logo.SetTexture(texture, 0, 0, 640, 480, 0, 0);
    frame = 0;
}

CLogo::~CLogo() {
    g_TextureManager.Release(texture);
}

int CLogo::Update() {
    ++frame;
    if (PendingScene()) {
        return kSceneLogo;
    }
    // The original reads the input state here but advances only on the timer.
    MenuCounters();
    return frame < 180 ? kSceneLogo : kSceneTitle;
}

bool CLogo::Draw() {
    if (g_Renderer.BeginScene()) {
        g_Renderer.Clear();
        logo.ResetTransform();
        logo.Draw();
        g_Renderer.EndScene();
        return true;
    }
    return false;
}

// Place both gear axes on the same pixel-center convention as the sprite quad.
// The unsigned dimensions convert to float before the double-precision half.
static inline void CenterGear(CSprite& sprite, unsigned int width, unsigned int height) {
    sprite.transform.origin.x = static_cast<float>(float(width) * 0.5 - 0.5);
    sprite.transform.origin.y = static_cast<float>(float(height) * 0.5 - 0.5);
}

CLoading::CLoading() {
    backdrop_texture = g_TextureManager.Load("data/scene/logo/kitou.bmp", 0, 0);
    backdrop.SetTexture(backdrop_texture, 0, 0, 640, 480);
    unsigned int width, height;
    gear_texture = g_TextureManager.Load("data/scene/logo/gear.bmp", &width, &height);
    gear.SetTexture(gear_texture, 0, 0, width, height);
    CenterGear(gear, width, height);
    frame = 0;
    RequestScene(kLoadBattle);
}

CLoading::~CLoading() {
    g_TextureManager.Release(backdrop_texture);
    g_TextureManager.Release(gear_texture);
}

int CLoading::Update() {
    ++frame;
    return PendingScene() ? kSceneLoading : kSceneBattle;
}

bool CLoading::Draw() {
    if (g_Renderer.BeginScene()) {
        g_Renderer.Clear();
        backdrop.Draw(0, 0);
        g_Renderer.SetFilterMode(kFilterLinear);
        gear.transform.rotation = static_cast<float>(frame);
        gear.Draw(582, 446);
        gear.transform.rotation = -static_cast<float>(frame);
        gear.Draw(605, 428);
        g_Renderer.SetFilterMode(kFilterPoint);
        g_Renderer.EndScene();
        return true;
    }
    return false;
}
