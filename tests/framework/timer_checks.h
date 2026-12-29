#pragma once

#include "framework/frame_timer.h"

#include <assert.h>

static void CheckFrameTimer() {
    FrameTimer& timer = g_FrameTimer;
    assert(timer.running && timer.worker.handle && timer.interval == 16);
    assert(!timer.extra_delay && timer.events.empty());
    HANDLE events[] = {FrameTimer::Register(), FrameTimer::Register()};
    assert(events[0] && events[1] && events[0] != events[1]);
    assert(timer.events.size() == 2);

    // Verify the live CRT-started timer before changing its timing parameters.
    assert(WaitForMultipleObjects(2, events, TRUE, 5000) == WAIT_OBJECT_0);
    timer.running = false;
    assert(WaitForSingleObject(timer.worker.handle, 5000) == WAIT_OBJECT_0);
    timer.worker.Join();
    assert(ResetEvent(events[0]) && ResetEvent(events[1]));

    // With the worker stopped, only Unregister can signal the removed event.
    HANDLE removed = FrameTimer::Register();
    assert(removed && timer.events.size() == 3);
    HANDLE observer;
    HANDLE process = GetCurrentProcess();
    assert(DuplicateHandle(process, removed, process, &observer, 0, FALSE, DUPLICATE_SAME_ACCESS));
    assert(WaitForSingleObject(observer, 0) == WAIT_TIMEOUT);
    assert(!FrameTimer::Unregister(0));
    assert(FrameTimer::Unregister(removed));
    assert(WaitForSingleObject(observer, 0) == WAIT_OBJECT_0);
    assert(!FrameTimer::Unregister(removed));
    assert(WaitForSingleObject(observer, 0) == WAIT_TIMEOUT);
    assert(CloseHandle(observer));
    assert(timer.events.size() == 2);
    assert(timer.events.front() == events[0] && timer.events.back() == events[1]);

    // Start another run with an extra delay and check its one-shot behavior.
    timer.interval = 4;
    timer.extra_delay = 2;
    timer.running = true;
    HANDLE worker = timer.worker.Launch(FrameTimer::TickThread, 0);
    assert(worker);
    assert(WaitForMultipleObjects(2, events, TRUE, 5000) == WAIT_OBJECT_0);
    timer.lock.Enter();
    timer.running = false;
    timer.lock.Leave();
    assert(WaitForSingleObject(worker, 5000) == WAIT_OBJECT_0);
    timer.worker.Join();
    assert(!timer.extra_delay);

    // Each registration creates an auto-reset event.
    assert(SetEvent(events[0]));
    assert(FrameTimer::Wait(events[0]) == 0);
    assert(WaitForSingleObject(events[0], 0) == WAIT_TIMEOUT);
    // The timer owns both handles. Its shutdown routine drains them at exit.
    timeEndPeriod(1);
}
