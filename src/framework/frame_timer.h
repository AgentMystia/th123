#pragma once

#include "core/critical_section.h"
#include "core/worker_thread.h"

#include <list>

class FrameTimer {
public:
    FrameTimer();
    ~FrameTimer();

    typedef std::list<HANDLE> Events;

    static DWORD WINAPI TickThread(void* argument);
    static HANDLE Register();
    static BOOL __stdcall Unregister(HANDLE event);
    static int __stdcall Wait(HANDLE event);

    CCriticalSection lock;
    WorkerThread worker;
    int interval;
    int extra_delay;
    Events events;
    bool running;
};

TH123_SIZE(FrameTimer, 0x3c);
TH123_OFFSET(FrameTimer, worker, 0x1c);
TH123_OFFSET(FrameTimer, interval, 0x24);
TH123_OFFSET(FrameTimer, events, 0x2c);
TH123_OFFSET(FrameTimer, running, 0x38);

extern FrameTimer g_FrameTimer;
