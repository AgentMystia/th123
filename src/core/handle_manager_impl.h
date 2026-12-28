#pragma once

#include "core/handle_free.h"
#include "core/pool_lock.h"

template <class T>
T* CHandleManager<T>::Lookup(ResourceHandle id) {
    NativeSectionGuard guard(lock);
    if (generations.size() > id.parts.index &&
        generations[id.parts.index] == id.parts.generation)
        return entries.at(id.parts.index);
    return 0;
}

template <class T>
T* CHandleManager<T>::Allocate(ResourceHandle* out) {
    NativeSectionGuard guard(lock);
    unsigned int index;
    if (free_slots.empty()) {
        index = storage.size();
        if (++generation > 0xffff) {
            generation = 1;
        }
        out->parts.index = static_cast<unsigned short>(index);
        out->parts.generation = static_cast<unsigned short>(generation);
        // Store the value in the deque so growth never invalidates a slot.
        storage.push_back(T());
        entries.push_back(&storage.back());
        generations.push_back(out->parts.generation);
    } else {
        index = free_slots.back();
        if (++generation > 0xffff) {
            generation = 1;
        }
        out->parts.index = static_cast<unsigned short>(index);
        out->parts.generation = static_cast<unsigned short>(generation);
        free_slots.erase(--free_slots.end());
        unsigned int next = out->parts.generation;
        generations[index] = next;
    }
    return entries.at(index);
}
