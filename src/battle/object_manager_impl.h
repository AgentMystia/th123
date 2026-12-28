#pragma once

#include "battle/object_manager.h"
#include "core/handle_manager_ex_impl.h"

template <class T, class Base>
TObjectManagerBase<T, Base>::~TObjectManagerBase() {
    this->ReleaseAll();
}

template <class T, class Base>
Base* TObjectManagerBase<T, Base>::Acquire() {
    T* object;
    {
        ResourceHandle handle;
        object = pool.Allocate(&handle);
        object->handle = handle;
    }
    active.push_back(object);
    return object;
}

template <class T, class Base>
void TObjectManagerBase<T, Base>::Reserve(unsigned int count) {
    while (active.size() < count) {
        Acquire();
    }
    this->ReleaseAll();
}

template <class T, class Base>
void TObjectManagerBase<T, Base>::ReleaseAll() {
    for (typename std::list<Base*>::iterator it = active.begin(); it != active.end(); ++it) {
        ResourceHandle handle = (*it)->handle;
        pool.Free(handle);
    }
    active.clear();
}

template <class T, class Base>
void TObjectManagerBase<T, Base>::Visit(void (Base::*function)()) {
    for (typename std::list<Base*>::iterator it = active.begin(); it != active.end(); ++it) {
        ((*it)->*function)();
    }
}

template <class T, class Base>
template <class First, class Second>
void TObjectManagerBase<T, Base>::Visit(void (Base::*function)(First, Second),
                                         First first, Second second) {
    for (typename std::list<Base*>::iterator it = active.begin(); it != active.end(); ++it) {
        ((*it)->*function)(first, second);
    }
}

template <class T, class Base>
template <class Arg>
void TObjectManagerBase<T, Base>::ForEach(void (Base::*function)(Arg), Arg argument) {
    for (typename std::list<Base*>::iterator it = active.begin(); it != active.end(); ++it) {
        ((*it)->*function)(argument);
    }
}

template <class T, class Base>
void TObjectManagerBase<T, Base>::ForEach(void (Base::*function)()) {
    typename std::list<Base*>::iterator it = active.begin();
    while (it != active.end()) {
        ((*it)->*function)();
        if ((*it)->lifetime) {
            ++it;
        } else {
            ResourceHandle handle = (*it)->handle;
            pool.Free(handle);
            it = active.erase(it);
        }
    }
}
