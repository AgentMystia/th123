#pragma once

#include <windows.h>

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
