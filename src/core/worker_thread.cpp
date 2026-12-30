#include "core/worker_thread.h"

WorkerThread::WorkerThread() {
    handle = 0;
}

WorkerThread::~WorkerThread() {
    Join();
}

// The session request launches through this entry even under whole-program optimization.
__declspec(noinline) bool WorkerThread::Start(LPTHREAD_START_ROUTINE entry, void* argument) {
    return Launch(entry, argument) != 0;
}

// Keep one polling loop even when LTCG inlines the owning destructor.
__declspec(noinline) void WorkerThread::Join() {
    if (handle) {
        SetThreadPriority(handle, THREAD_PRIORITY_TIME_CRITICAL);
        // The original polls until completion. Workers must never return STILL_ACTIVE.
        DWORD code = STILL_ACTIVE;
        while (code == STILL_ACTIVE) {
            GetExitCodeThread(handle, &code);
        }
        CloseHandle(handle);
        handle = 0;
    }
}

void WorkerThread::SetPriority(int priority) {
    SetThreadPriority(handle, priority);
}

bool WorkerThread::IsRunning() const {
    if (handle) {
        DWORD code;
        GetExitCodeThread(handle, &code);
        return code == STILL_ACTIVE;
    }
    return false;
}
