#include "core/critical_section_cleanup.h"

CCriticalSection::CCriticalSection() {
    InitializeCriticalSection(&section);
}

void CCriticalSection::Enter() {
    EnterCriticalSection(&section);
}

void CCriticalSection::Leave() {
    LeaveCriticalSection(&section);
}
