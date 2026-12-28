#include "framework/scenes.h"
#include "graphics/renderer.h"
#include "input/controls.h"

Opening::Opening() {
    opening.Initialize();
    opening.Load("data/scene/opening/opening.txt");
    unknown_9c = true;
}

Opening::~Opening() {
    opening.Clear();
}

int Opening::Update() {
    if (opening.Update()) {
        return MenuCounters()->buttons[0] == 1 ? kSceneTitle : kSceneOpening;
    }
    return kSceneTitle;
}

bool Opening::Draw() {
    if (g_Renderer.BeginScene()) {
        g_Renderer.Clear();
        opening.Draw();
        g_Renderer.EndScene();
        return true;
    }
    return false;
}
