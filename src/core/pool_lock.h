#pragma once

#include "core/critical_section.h"

// The audio and texture pools call Win32 directly. Character pools use the
// out-of-line CCriticalSection operations. Both guards keep the same owner.
class NativeSectionGuard {
public:
    explicit NativeSectionGuard(CCriticalSection& section) : lock(section) {
        Enter(lock);
    }
    ~NativeSectionGuard() {
        Leave(lock);
    }
    static void Enter(CCriticalSection& lock) {
        EnterCriticalSection(&lock.section);
    }
    static void Leave(CCriticalSection& lock) {
        LeaveCriticalSection(&lock.section);
    }
private:
    NativeSectionGuard(const NativeSectionGuard&);
    NativeSectionGuard& operator=(const NativeSectionGuard&);
    CCriticalSection& lock;
};

template <class T>
struct SlotLock {
    typedef SectionGuard Guard;

    static void Enter(CCriticalSection& lock) { lock.Enter(); }
    static void Leave(CCriticalSection& lock) { lock.Leave(); }
};
