// Start the timer after both device lifetime objects have been registered.
#pragma init_seg(".CRT$XCX")

#include "framework/frame_timer.h"

#include <mmsystem.h>

// VC8 calls the shared list cleanup after the timer has closed its handles.
template __declspec(noinline) void FrameTimer::Events::_Tidy();

FrameTimer g_FrameTimer;

FrameTimer::FrameTimer() {
    interval = 16;
    extra_delay = 0;
    running = true;
    timeBeginPeriod(1);
    events.clear();
    SetThreadPriority(worker.Launch(TickThread, 0), THREAD_PRIORITY_TIME_CRITICAL);
}

FrameTimer::~FrameTimer() {
    // Stop the producer before waking any remaining waiters.
    running = false;
    worker.Join();
    EnterCriticalSection(&lock.section);
    Events::iterator it = events.begin();
    const Events::iterator end = events.end();
    for (; it != end; ++it) {
        SetEvent(*it);
        CloseHandle(*it);
    }
    events.clear();
    LeaveCriticalSection(&lock.section);
}
