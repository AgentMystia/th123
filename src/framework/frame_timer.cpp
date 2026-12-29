#include "framework/frame_timer.h"

#include <mmsystem.h>

DWORD WINAPI FrameTimer::TickThread(void*) {
    HANDLE timer = CreateEventA(0, FALSE, FALSE, 0);
    // Distribute the peak timing error over the next sixty ticks. Round to
    // single precision before comparing and carry sub-millisecond fractions.
    float correction = 0;
    float peak = 0;
    float fraction = 0;
    int total = 0;
    DWORD start = timeGetTime();
    while (g_FrameTimer.running) {
        DWORD now = timeGetTime();
        int overrun = now - start - 1000;
        if (overrun >= 0) {
            peak = peak > float(total - 60.0f * g_FrameTimer.interval - overrun)
                 ? peak : float(total - 60.0f * g_FrameTimer.interval - overrun);
            correction = peak / 60.0f;
            total = 0;
            start += 1000;
        }

        fraction += correction;
        total += g_FrameTimer.interval;
        int extra = 0;
        if (fraction >= 1.0f) {
            fraction -= 1.0f;
            extra = 1;
            total += extra;
        }

        if (g_FrameTimer.extra_delay) {
            WaitForSingleObject(timer, g_FrameTimer.extra_delay + g_FrameTimer.interval + extra);
            g_FrameTimer.extra_delay = 0;
            total = 0;
            start = now;
        } else {
            WaitForSingleObject(timer, g_FrameTimer.interval + extra);
        }

        EnterCriticalSection(&g_FrameTimer.lock.section);
        Events::const_iterator it = g_FrameTimer.events.begin();
        const Events::const_iterator end = g_FrameTimer.events.end();
        for (; it != end; ++it) {
            SetEvent(*it);
        }
        LeaveCriticalSection(&g_FrameTimer.lock.section);
    }
    CloseHandle(timer);
    return 0;
}

HANDLE FrameTimer::Register() {
    HANDLE event = 0;
    EnterCriticalSection(&g_FrameTimer.lock.section);
    g_FrameTimer.events.push_back(event);
    g_FrameTimer.events.back() = CreateEventA(0, FALSE, FALSE, 0);
    LeaveCriticalSection(&g_FrameTimer.lock.section);
    return g_FrameTimer.events.back();
}

// VC8 emits this removal out of line, sharing the iterator return path.
template __declspec(noinline) FrameTimer::Events::iterator
std::list<HANDLE>::erase(FrameTimer::Events::iterator);

BOOL __stdcall FrameTimer::Unregister(HANDLE event) {
    BOOL result = FALSE;
    EnterCriticalSection(&g_FrameTimer.lock.section);
    Events::iterator it;
    it = g_FrameTimer.events.begin();
    Events::iterator end = g_FrameTimer.events.end();
    for (; it != end; ++it) {
        if (*it == event) {
            SetEvent(*it);
            result = CloseHandle(*it);
            g_FrameTimer.events.erase(it);
            break;
        }
    }
    LeaveCriticalSection(&g_FrameTimer.lock.section);
    return result;
}

int __stdcall FrameTimer::Wait(HANDLE event) {
    if (TryEnterCriticalSection(&g_FrameTimer.lock.section) > 0) {
        Events::const_iterator it = g_FrameTimer.events.begin();
        const Events::const_iterator end = g_FrameTimer.events.end();
        for (; it != end; ++it) {
            if (*it == event) {
                break;
            }
        }
        LeaveCriticalSection(&g_FrameTimer.lock.section);
        if (it != end) {
            WaitForSingleObject(*it, INFINITE);
        }
    }
    return 0;
}
