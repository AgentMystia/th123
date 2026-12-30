#pragma once

#include "pattern/shared.h"

namespace pattern {

template <class T>
inline void DeleteObject(T* object) {
    delete object;
}

template <class T>
struct Owner : ControlBlock {
    T* object;
    explicit Owner(T* object) : object(object) {}
    virtual void Dispose() { DeleteObject(object); }
    virtual void* Deleter(const std::type_info&) { return NULL; }
};

}
