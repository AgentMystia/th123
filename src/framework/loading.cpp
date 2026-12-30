#include "framework/scenes.h"

#include "framework/loading_view.h"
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

CLoading::CLoading() {
    LoadBackdrop(*this);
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
        DrawBackdrop(*this);
        g_Renderer.EndScene();
        return true;
    }
    return false;
}
