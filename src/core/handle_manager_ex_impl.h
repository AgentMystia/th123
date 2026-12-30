#pragma once

#include "core/handle_manager_ex.h"
#include "core/pool_lock.h"

#include <new>

template <class T>
void CHandleManagerEx<T>::Free(ResourceHandle id) {
    SlotLock<T>::Enter(lock);
    if (generations[id.parts.index] == id.parts.generation) {
        generations[id.parts.index] = 0;
        entries.at(id.parts.index)->~T();
        free_slots.push_back(id.parts.index);
    }
    SlotLock<T>::Leave(lock);
}

template <class T>
T* CHandleManagerEx<T>::Allocate(ResourceHandle* out) {
    typename SlotLock<T>::Guard guard(lock);
    unsigned int index;
    // Recycle the most recently freed slot. Zero is reserved for inactive
    // slots, so the 16-bit generation wraps from 0xffff to 1.
    if (free_slots.empty()) {
        index = entries.size();
        if (++generation > 0xffff) {
            generation = 1;
        }
        out->parts.index = static_cast<unsigned short>(index);
        out->parts.generation = static_cast<unsigned short>(generation);
        entries.push_back(new T);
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
        new (entries.at(index)) T;
    }
    return entries.at(index);
}

template <class T>
T* CHandleManagerEx<T>::Lookup(ResourceHandle id) {
    typename SlotLock<T>::Guard guard(lock);
    if (generations.size() > id.parts.index &&
        generations[id.parts.index] == id.parts.generation)
        return entries.at(id.parts.index);
    return 0;
}
