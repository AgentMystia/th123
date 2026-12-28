#include "framework/scenes.h"
#include "../battle/manager_stub.h"
#include "battle/screen_fade.h"
#include "game/scene.h"
#include "game/scene_menus.h"
#include "game/state.h"
#include "graphics/renderer.h"
#include "io/game_config.h"

#include <assert.h>

CBattleManagerBase* g_BattleManager;
ScreenFade g_ScreenFade;
CRenderer g_Renderer;

static int begin_count;
static int draw_count;
static int end_count;
static int menu_closes;
static int reset_requests;
static bool available;

void CRenderer::OnDeviceLost() {}
void CRenderer::OnDeviceReset() {}
bool CRenderer::BeginScene() {
    ++begin_count;
    return available;
}
void CRenderer::EndScene() {
    assert(draw_count == end_count + 1);
    ++end_count;
}

void CloseSceneMenus() { ++menu_closes; }

bool RequestScene(int task) {
    assert(task == kResetBattle);
    ++reset_requests;
    return true;
}

class BattleManager : public ManagerStub<CBattleManagerBase> {
public:
    virtual void Load(MatchSetup*) { assert(false); }
    virtual int Update() { return result; }
    virtual void Draw() {
        assert(available);
        ++draw_count;
    }
    int result;
};

static void CheckTransitions(CBattle& scene, BattleManager& manager) {
    manager.result = 0;
    assert(scene.Update() == kSceneBattle);
    manager.result = 3;
    assert(scene.Update() == kSceneEnding);
    manager.result = 2;
    assert(scene.Update() == kSceneTitle);

    manager.result = 1;
    SetReplayMode(0);
    g_GameMode = 0;
    assert(scene.Update() == kSceneSelectScenario);
    g_GameMode = 1;
    assert(scene.Update() == kSceneSelectScenario);
    g_GameMode = 2;
    assert(scene.Update() == kSceneSelect);
    SetReplayMode(2);
    assert(scene.Update() == kSceneTitle);
}

static void CheckDrawing(CBattle& scene) {
    GetGameConfig()->frame_skip = 1;
    available = true;
    assert(!scene.Draw() && begin_count == 0);
    assert(scene.Draw() && begin_count == 1 && end_count == 1);
    assert(!scene.Draw() && begin_count == 1);

    // Disabling the option bypasses the toggle without resetting its phase.
    GetGameConfig()->frame_skip = 0;
    assert(scene.Draw() && begin_count == 2 && end_count == 2);
    GetGameConfig()->frame_skip = 1;
    available = false;
    assert(!scene.Draw() && begin_count == 3);
    assert(draw_count == 2 && end_count == 2);
}

int main() {
    BattleManager manager;
    g_BattleManager = &manager;
    {
        CBattle scene;
        CheckTransitions(scene, manager);
        CheckDrawing(scene);

        FadeOut(0xff880000, 0);
        scene.Leave(kSceneTitle);
        assert(menu_closes == 1 && !reset_requests);
        assert(!g_ScreenFade.color && !g_ScreenFade.alpha && !g_ScreenFade.speed);
    }
    assert(reset_requests == 1);
    g_BattleManager = 0;
    return 0;
}
