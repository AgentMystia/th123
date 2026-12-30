#include "core/worker_thread.h"

#include <assert.h>
#include <errno.h>
#include <string.h>

struct SignalPair {
    HANDLE ready;
    HANDLE release;
    DWORD thread_id;
};

static DWORD WINAPI WaitForRelease(void* argument) {
    SignalPair* signals = static_cast<SignalPair*>(argument);
    signals->thread_id = GetCurrentThreadId();
    // The VC8 runtime keeps errno and the strtok cursor in per-thread storage.
    char fields[] = "left,right";
    assert(!strcmp(strtok(fields, ","), "left"));
    errno = ERANGE;
    assert(SetEvent(signals->ready));
    assert(WaitForSingleObject(signals->release, 30000) == WAIT_OBJECT_0);
    assert(errno == ERANGE);
    assert(!strcmp(strtok(NULL, ","), "right"));
    return 42;
}

static DWORD WINAPI Count(void* argument) {
    ++*static_cast<int*>(argument);
    return 0;
}

int main() {
    int count = 0;
    {
        WorkerThread worker;
        assert(!worker.handle && !worker.IsRunning());
        worker.Join();
        SignalPair signals = { CreateEventA(0, TRUE, FALSE, 0), CreateEventA(0, TRUE, FALSE, 0) };
        assert(signals.ready && signals.release);
        char fields[] = "first,second";
        assert(!strcmp(strtok(fields, ","), "first"));
        errno = EDOM;
        assert(worker.Start(WaitForRelease, &signals));
        assert(WaitForSingleObject(signals.ready, 30000) == WAIT_OBJECT_0);
        assert(worker.id == signals.thread_id && worker.IsRunning());
        assert(errno == EDOM);
        assert(!strcmp(strtok(NULL, ","), "second"));
        worker.SetPriority(THREAD_PRIORITY_NORMAL);
        assert(SetEvent(signals.release));
        assert(WaitForSingleObject(worker.handle, 30000) == WAIT_OBJECT_0);
        assert(!worker.IsRunning());
        DWORD code;
        assert(GetExitCodeThread(worker.handle, &code) && code == 42);
        assert(CloseHandle(signals.release) && CloseHandle(signals.ready));

        // Start joins the previous thread. Scope exit joins the final one.
        assert(worker.Start(Count, &count));
        assert(worker.Start(Count, &count));
    }
    assert(count == 2);
    return 0;
}
