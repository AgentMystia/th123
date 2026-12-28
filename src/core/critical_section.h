#pragma once

#include "layout.h"

#include <windows.h>

class CCriticalSection {
public:
    CCriticalSection();
    virtual ~CCriticalSection();

    void Enter();
    void Leave();

    CRITICAL_SECTION section;
};

TH123_SIZE(CCriticalSection, 0x1c);
TH123_OFFSET(CCriticalSection, section, 0x04);

class SectionGuard {
public:
    explicit SectionGuard(CCriticalSection& section) : lock(section) {
        lock.Enter();
    }
    ~SectionGuard() {
        lock.Leave();
    }

private:
    SectionGuard(const SectionGuard&);
    SectionGuard& operator=(const SectionGuard&);

    CCriticalSection& lock;
};
