#pragma once

#include "core/handle_manager_ex.h"
#include <new>

// Free ends the lifetime of an object but keeps its allocation for the next
// placement new. A manager can contain both live and inactive slots at exit.
template <class T>
CHandleManagerEx<T>::~CHandleManagerEx() {
    for (unsigned int i = 0; i < entries.size(); ++i) {
#ifndef TH123_MATCH_RETAIL_LAYOUT
        if (i < generations.size() && !generations[i]) {
            ::operator delete(entries[i]);
            continue;
        }
#endif
        // The original performs a virtual deleting destructor call for every
        // non-null slot, including ones whose lifetime ended in Free.
        delete entries[i];
    }
}
