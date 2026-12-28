#pragma once

#include "core/worker_thread.h"

enum SceneTask {
    kNoSceneTask,
    kLoadCommon,
    kCreateBattleManagers,
    kLoadBattle,
    kLoadOpponent,
    kResetBattle
};

extern WorkerThread g_SceneWorker;
extern int g_NextScene;

int PendingScene();
bool RequestScene(int task);
DWORD WINAPI LoadScene(void* argument);
