#include "game/scene.h"
#include "game/scene_tasks.h"
#include "battle/match_setup.h"

#include <objbase.h>

DWORD WINAPI LoadScene(void*) {
    if (FAILED(CoInitialize(0))) {
        return 0;
    }
    switch (g_NextScene) {
    case kLoadCommon:
        g_SceneWorker.SetPriority(THREAD_PRIORITY_NORMAL);
        LoadCommonResources();
        break;
    case kCreateBattleManagers:
        g_SceneWorker.SetPriority(THREAD_PRIORITY_NORMAL);
        CreateBattleManagers();
        break;
    case kLoadBattle:
        g_SceneWorker.SetPriority(THREAD_PRIORITY_NORMAL);
        LoadBattle(&g_MatchSetup);
        break;
    case kLoadOpponent:
        g_SceneWorker.SetPriority(THREAD_PRIORITY_NORMAL);
        LoadOpponent();
        break;
    case kResetBattle:
        g_SceneWorker.SetPriority(THREAD_PRIORITY_IDLE);
        ResetBattle();
        break;
    }
    CoUninitialize();
    g_NextScene = kNoSceneTask;
    return 0;
}
