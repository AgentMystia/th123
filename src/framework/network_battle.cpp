#include "framework/scenes.h"
#include "battle/battle_manager.h"
#include "game/mode.h"
#include "game/network_display.h"
#include "game/poll_interval.h"
#include "input/controls.h"
#include "input/direct_input.h"
#include "input/menu.h"
#include "input/profile.h"
#include "io/game_config.h"
#include "replay/replay.h"
#include "sound/settings.h"

CBattleSV::CBattleSV() {}
CBattleCL::CBattleCL() {}
CBattleWatch::CBattleWatch() {}

namespace {

template<class Scene>
__forceinline void EnterBattle(Scene& scene) {
    CNetworkBase* session = CurrentNetwork();
    PollInterval delay(16);
    while (!session->EnterScene(kSceneBattle) && !session->Disconnected()) {
        delay.Wait();
    }
    scene.local_input = Profile(0)->controller.manager;
}

template<class Scene>
__forceinline int UpdateBattle(Scene& scene, int battle, int selection) {
    CNetworkBase* session = CurrentNetwork();
    if (session->Disconnected()) {
        return kSceneTitle;
    }
    if (!HasVisibleMenu() && g_BattleManager->phase != CBattleManagerBase::kResults) {
        scene.local_input->Update();
        session->PollInputs();
        if (session->PeerScene() != kSceneSelect) {
            while (session->AdvanceFrame()) {
                switch (g_BattleManager->Update()) {
                case 1:
                    session->MarkReplayEnd();
                    return selection;
                }
            }
            session->CopyReplayInputs();
        } else {
            session->MarkReplayEnd();
            return selection;
        }
    } else {
        session->MarkReplayEnd();
        switch (g_BattleManager->Update()) {
        case 1:
            // Both sides use the host selection ID when leaving the results menu.
            if (selection == kSceneSelectCL) {
                MenuInput()->Clear();
            }
            return kSceneSelectSV;
        }
    }
    return battle;
}

} // namespace

void CBattleSV::Enter(int) {
    EnterBattle(*this);
}

void CBattleCL::Enter(int) {
    EnterBattle(*this);
}

int CBattleSV::Update() {
    return UpdateBattle(*this, kSceneBattleSV, kSceneSelectSV);
}

int CBattleCL::Update() {
    return UpdateBattle(*this, kSceneBattleCL, kSceneSelectCL);
}

void CBattleWatch::Enter(int) {
    CNetworkBase* session = CurrentNetwork();
    PollInterval delay(16);
    while (CurrentReplay()->InputCount() < 5) {
        session->PollWatch();
        if (session->Disconnected()) {
            break;
        }
        delay.Wait();
    }
}

void CBattleWatch::Leave(int) {
    SetSoundVolume(GetGameConfig()->sound_volume);
}

int CBattleWatch::Update() {
    CNetworkBase* session = CurrentNetwork();
    if (session->Disconnected() || KeyPressed(DIK_ESCAPE) ||
        MenuCounters()->buttons[0] == 1 || MenuCounters()->buttons[1] == 1) {
        return kSceneTitle;
    }
    session->PollWatch();
    if (session->PeerScene() != kSceneSelect) {
        while (session->AdvanceFrame()) {
            switch (g_BattleManager->Update()) {
            case 1:
            case 2:
                return kSceneLoadingWatch;
            }
            if (g_BattleManager->phase == CBattleManagerBase::kResults) {
                session->SaveWatchReplay();
                return kSceneLoadingWatch;
            }
        }
        return kSceneBattleWatch;
    }
    session->SaveWatchReplay();
    return kSceneLoadingWatch;
}
