#pragma once

#include "core/handle_manager.h"

// Unlike CHandleManager, this pool owns separately allocated slots. Free
// destroys the object but retains its storage until the slot is reused.
template <class T>
class CHandleManagerEx {
public:
    CHandleManagerEx() {
        generation = 0;
    }
    virtual ~CHandleManagerEx();
    T* Allocate(ResourceHandle* out);
    T* Lookup(ResourceHandle id);
    // A handle must identify a slot in this pool. A stale generation is ignored.
    void Free(ResourceHandle handle);

    std::vector<T*> entries;
    std::vector<unsigned int> generations;
    std::list<unsigned int> free_slots;
    unsigned int generation;
    CCriticalSection lock;
};
