#pragma once

#include "core/handle_manager.h"

template<class T>
void CHandleManager<T>::Free(ResourceHandle id) {
    EnterCriticalSection(&lock.section);
    // Free expects an allocated index. Only the generation is checked.
    if (generations[id.parts.index] == id.parts.generation) {
        generations[id.parts.index] = 0;
        free_slots.push_back(id.parts.index);
    }
    LeaveCriticalSection(&lock.section);
}
