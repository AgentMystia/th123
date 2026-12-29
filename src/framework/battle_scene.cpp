#include "framework/scenes.h"

#include "battle/battle_manager.h"
#include "battle/screen_fade.h"
#include "game/mode.h"
#include "game/scene.h"
#include "game/scene_menus.h"
#include "graphics/renderer.h"
#include "io/game_config.h"

CBattle::CBattle() : skip_frame(false) {}

CBattle::~CBattle() {
    RequestScene(kResetBattle);
}

void CBattle::Leave(int) {
    CloseSceneMenus();
    FadeIn(0, 0);
}

int CBattle::Update() {
    switch (g_BattleManager->Update()) {
    case 1:
        if (ReplayMode() == kReplayPlayback) {
            return kSceneTitle;
        }
        if (GameMode() == 0 || GameMode() == 1) {
            return kSceneSelectScenario;
        }
        return kSceneSelect;
    case 2:
        return kSceneTitle;
    case 3:
        return kSceneEnding;
    default:
        return kSceneBattle;
    }
}

bool CBattle::Draw() {
    if (GetGameConfig()->frame_skip == 1) {
        skip_frame = !skip_frame;
        if (skip_frame) {
            return false;
        }
    }
    if (g_Renderer.BeginScene()) {
        g_BattleManager->Draw();
        g_Renderer.EndScene();
        return true;
    }
    return false;
}
