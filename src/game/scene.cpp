#include "game/scene.h"
#include "game/poll_interval.h"

WorkerThread g_SceneWorker;
int g_NextScene;

int PendingScene() {
    return g_NextScene;
}

bool RequestScene(int task) {
    PollInterval delay(16);
    while (g_SceneWorker.IsRunning()) {
        delay.Wait();
    }
    g_NextScene = task;
    return g_SceneWorker.Start(LoadScene, 0);
}
