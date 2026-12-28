#include "framework/scenes.h"
#include "battle/match_setup.h"
#include "core/character_name.h"
#include "game/scene_menus.h"
#include "game/story_manager.h"
#include "graphics/renderer.h"
#include "input/controls.h"
#include "input/menu.h"
#include "sound/track.h"

#include <stdio.h>

Ending::Ending() {
    playing = true;
    rolling = false;
    fading = false;
    opacity = 0;
}

Ending::~Ending() {
    credits.Clear();
}

void Ending::Enter(int previous_id) {
    char path[MAX_PATH];
    sprintf_s(path, sizeof path, "data/scene/staffroll/staffroll_%s.txt",
              CharacterName(GetMatchSetup()->players[0].character));
    g_StoryManager->LoadEnding();
    credits.Initialize();
    credits.Load(path);
}

void Ending::Leave(int next_id) {
    CloseSceneMenus();
}

int Ending::Update() {
    if (fading && opacity < 255) {
        opacity += 15;
    }
    if (HasVisibleMenu()) {
        return g_RequestedMenu == kNoMenu ? kSceneEnding : kSceneTitle;
    }
    // Unlike the versus result screen, only a zero status ends playback.
    if (playing) {
        if (!g_StoryManager->Update()) {
            playing = false;
        }
        if (g_StoryManager->scenario.signal) {
            rolling = true;
        }
    }
    if (rolling) {
        if (!credits.Update()) {
            rolling = false;
            return kSceneTitle;
        }
        if (credits.notification && playing) {
            g_StoryManager->scenario.paused = false;
        }
    }
    if (!playing && KeyPressed(1)) {
        if (rolling) {
            FadeOutStageTrack(1000, 0);
        }
        return kSceneTitle;
    }
    return kSceneEnding;
}

bool Ending::Draw() {
    if (!g_Renderer.BeginScene()) {
        return false;
    }
    g_Renderer.Clear();
    if (opacity < 255) {
        g_StoryManager->Draw();
        credits.Draw();
    }
    if (opacity) {
        g_Renderer.DrawRect(0, 0, 640, 480, D3DCOLOR_ARGB(opacity, 0, 0, 0), true);
    }
    g_Renderer.EndScene();
    return true;
}
