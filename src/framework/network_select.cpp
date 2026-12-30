#include "framework/scenes.h"
#include "game/match.h"
#include "game/mode.h"
#include "game/network_display.h"
#include "game/poll_interval.h"
#include "input/controls.h"
#include "input/direct_input.h"

CSelectSV::CSelectSV() {}
CSelectCL::CSelectCL() {}

namespace {

template<class Scene>
__forceinline void EnterSelection(Scene& scene, int previous_id) {
    CNetworkBase* session = CurrentNetwork();
    PollInterval delay(16);
    while (!session->EnterScene(kSceneSelect) && !session->Disconnected()) {
        delay.Wait();
    }
    session->selected_input = session->source_input;
    scene.CSelect::Enter(previous_id);
    scene.submitted = false;
}

template<class Scene>
__forceinline int UpdateSelectionFrame(Scene& scene, CNetworkBase* session, int selection, int loading) {
    if (scene.submitted) {
        if (session->SetupReady()) {
            session->FinishSelection();
            if (session->ReadSetup(scene.setup)) {
                return loading;
            }
        }
    } else {
        session->PollInputs();
        while (session->AdvanceFrame()) {
            scene.inputs[0]->Update();
            scene.inputs[1]->Update();
            if (scene.UpdateSelection() == kSceneLoading) {
                session->SubmitSetup(scene.setup);
                scene.submitted = true;
                break;
            }
        }
    }
    return selection;
}

} // namespace

void CSelectSV::Enter(int previous_id) {
    EnterSelection(*this, previous_id);
}

void CSelectCL::Enter(int previous_id) {
    EnterSelection(*this, previous_id);
}

int CSelectSV::Update() {
    CNetworkBase* session = CurrentNetwork();
    if (session->Disconnected() || KeyPressed(DIK_ESCAPE)) {
        return kSceneTitle;
    }
    return UpdateSelectionFrame(*this, session, kSceneSelectSV, kSceneLoadingSV);
}

int CSelectCL::Update() {
    CNetworkBase* session = CurrentNetwork();
    if (GameMode() != kClientMode || KeyPressed(DIK_ESCAPE) || session->Disconnected()) {
        return kSceneTitle;
    }
    if (g_DirectInput.KeyDown(DIK_LSHIFT) || g_DirectInput.KeyDown(DIK_RSHIFT)) {
        for (int i = 0; i < 9; ++i) {
            if (g_DirectInput.KeyDown(DIK_1 + i)) {
                session->SetDelay(i);
            }
        }
    }
    return UpdateSelectionFrame(*this, session, kSceneSelectCL, kSceneLoadingCL);
}
