#include "game/scene.h"

// This unnamed event is never signaled. Each wait ends after the given timeout.
class PollInterval {
public:
    explicit PollInterval(DWORD milliseconds)
        : event(CreateEventA(0, FALSE, FALSE, 0)), duration(milliseconds) {}

    ~PollInterval() {
        CloseHandle(event);
    }

    void Wait() {
        WaitForSingleObject(event, duration);
    }

private:
    PollInterval(const PollInterval&);
    PollInterval& operator=(const PollInterval&);

    HANDLE event;
    DWORD duration;
};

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
