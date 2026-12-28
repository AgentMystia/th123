#include "game/scene.h"
#include "game/scene_tasks.h"
#include "game/battle_loader.h"
#include "game/state.h"
#include "../battle/manager_stub.h"
#include "battle/match_setup.h"

#include <assert.h>

// Use real worker creation and dispatch. Replace resource acquisition at the
// boundary so no asset files or rendering context are needed.
static HANDLE entered;
static HANDLE resume;
static int task;
static int selected;
static DWORD thread_id;

static void Visit(int value) {
    assert(!task && PendingScene() == value);
    task = value;
    thread_id = GetCurrentThreadId();
}

void LoadCommonResources() {
    Visit(kLoadCommon);
    assert(SetEvent(entered));
    assert(WaitForSingleObject(resume, 30000) == WAIT_OBJECT_0);
}

void LoadOpponent() {
    Visit(kLoadOpponent);
}

void ResetBattle() {
    Visit(kResetBattle);
}

void DestroyBattleManagers() {
    Visit(kCreateBattleManagers);
    selected = -1;
}

static void Select(int mode) {
    assert(selected == -1);
    selected = mode;
}

void CreateStoryManagers() { Select(0); }
void CreateArcadeManagers() { Select(1); }
void CreateScenarioManagers() { Select(7); }
void CreateVersusManagers() { Select(2); }

class TestBattle : public ManagerStub<CBattleManagerBase> {
    virtual void Load(MatchSetup* match) {
        assert(match == &g_MatchSetup);
        Visit(kLoadBattle);
    }
};

static void Run(int value) {
    task = 0;
    assert(RequestScene(value));
    if (value == kLoadCommon) {
        assert(WaitForSingleObject(entered, 30000) == WAIT_OBJECT_0);
        assert(PendingScene() == value && g_SceneWorker.IsRunning());
        assert(SetEvent(resume));
    }
    assert(WaitForSingleObject(g_SceneWorker.handle, 30000) == WAIT_OBJECT_0);
    assert(!g_SceneWorker.IsRunning());
    assert(PendingScene() == kNoSceneTask);
    assert(task == value && thread_id == g_SceneWorker.id);
    assert(thread_id != GetCurrentThreadId());
}

int main() {
    entered = CreateEventA(0, TRUE, FALSE, 0);
    resume = CreateEventA(0, TRUE, FALSE, 0);
    assert(entered && resume && PendingScene() == kNoSceneTask);
    Run(kLoadCommon);
    assert(CloseHandle(entered) && CloseHandle(resume));

    for (int mode = 0; mode <= 8; ++mode) {
        g_GameMode = mode;
        selected = -2;
        Run(kCreateBattleManagers);
        assert(selected == ((mode == 0 || mode == 1 || mode == 7) ? mode : 2));
    }

    TestBattle battle;
    g_BattleManager = &battle;
    Run(kLoadBattle);
    Run(kLoadOpponent);
    Run(kResetBattle);
    g_SceneWorker.Join();
    assert(!g_SceneWorker.handle);
    g_BattleManager = 0;
    return 0;
}
