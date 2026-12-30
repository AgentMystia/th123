#pragma once

#include "core/critical_section.h"

// Both the startup group and the stream pool inline the Win32 cleanup.
// The other pools call the out-of-line destructor through the public interface.
inline CCriticalSection::~CCriticalSection() {
    DeleteCriticalSection(&section);
}
