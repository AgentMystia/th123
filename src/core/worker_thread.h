#pragma once

#include "layout.h"
#include <windows.h>

class WorkerThread {
public:
    WorkerThread();
    ~WorkerThread();

    // A caller that waits on the native handle still leaves ownership here.
    HANDLE Launch(LPTHREAD_START_ROUTINE entry, void* argument) {
        Join();
        handle = CreateThread(0, 0, entry, argument, 0, &id);
        return handle;
    }
    bool Start(LPTHREAD_START_ROUTINE entry, void* argument);
    bool IsRunning() const;
    void SetPriority(int priority);
    void Join();

    HANDLE handle;
    DWORD id;

private:
    WorkerThread(const WorkerThread&);
    WorkerThread& operator=(const WorkerThread&);
};

TH123_SIZE(WorkerThread, 8);
