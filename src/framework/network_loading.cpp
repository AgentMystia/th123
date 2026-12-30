#include "framework/scenes.h"
#include "framework/loading_view.h"
#include "battle/match_setup.h"
#include "core/sound.h"
#include "game/mode.h"
#include "game/network_display.h"
#include "game/scene.h"
#include "input/controls.h"
#include "input/direct_input.h"
#include "replay/replay.h"

CLoadingSV::CLoadingSV() {}
CLoadingCL::CLoadingCL() {}

int CLoadingSV::Update() {
    switch (CLoading::Update()) {
    case kSceneBattle:
        return kSceneBattleSV;
    case kSceneLoading:
        return kSceneLoadingSV;
    default:
        return kSceneBattleSV;
    }
}

int CLoadingCL::Update() {
    switch (CLoading::Update()) {
    case kSceneBattle:
        return kSceneBattleCL;
    case kSceneLoading:
        return kSceneLoadingCL;
    default:
        return kSceneBattleCL;
    }
}

CLoadingWatch::CLoadingWatch() {
    LoadBackdrop(*this);
    guide.Load(22);
    guide.visible = true;
    frame = 0;
    state = kWaiting;
    CurrentNetwork()->SetScene(kSceneSelect);
}

CLoadingWatch::~CLoadingWatch() {
    g_TextureManager.Release(gear_texture);
    g_TextureManager.Release(backdrop_texture);
}

void CLoadingWatch::Enter(int previous_id) {
    if (previous_id != kSceneTitle) {
        PlayStageTrack("data/bgm/op2.ogg");
    }
}

int CLoadingWatch::Update() {
    CNetworkBase* session = CurrentNetwork();
    ++frame;
    guide.Update();
    session->PollWatch();
    if (state == kWaiting) {
        if (session->Disconnected() || KeyPressed(DIK_ESCAPE) ||
            MenuCounters()->buttons[0] == 1 || MenuCounters()->buttons[1] == 1) {
            return kSceneTitle;
        }
        if (session->ReadSetup(GetMatchSetup())) {
            CurrentReplay()->Initialize(1, GameMode());
            CurrentReplay()->BeginRound(0, GetMatchSetup());
            RequestScene(kLoadBattle);
            state = kLoading;
        }
        return kSceneLoadingWatch;
    }
    if (state == kLoading && PendingScene() == kLoadBattle) {
        return kSceneLoadingWatch;
    }
    return kSceneBattleWatch;
}

bool CLoadingWatch::Draw() {
    if (g_Renderer.BeginScene()) {
        DrawBackdrop(*this);
        guide.Draw();
        g_Renderer.EndScene();
        return true;
    }
    return false;
}
