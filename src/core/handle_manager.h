#pragma once

#include "core/critical_section.h"

#include <deque>
#include <list>
#include <vector>

// A slot can be reused. The high half changes when a new resource claims it.
struct ResourceHandle {
    ResourceHandle(unsigned int raw = 0) : value(raw) {}
    operator unsigned int() const { return value; }

    struct Parts {
        unsigned short index;
        unsigned short generation;
    };

    union {
        unsigned int value;
        Parts parts;
    };
};

TH123_SIZE(ResourceHandle, 4);

template<class T>
class CHandleManager {
public:
    CHandleManager() { generation = 0; }
    virtual ~CHandleManager() {}

    T* Allocate(ResourceHandle* out);
    void Free(ResourceHandle id);
    // Return the slot for a live handle. A mismatched generation returns null.
    T* Lookup(ResourceHandle id);

    // Deque elements retain their addresses as new resources are appended.
    std::deque<T> storage;
    std::vector<T*> entries;
    std::vector<unsigned int> generations;
    std::list<unsigned int> free_slots;
    unsigned int generation;
    CCriticalSection lock;
};
