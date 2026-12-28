#pragma once

#include "core/handle_manager_ex.h"

template <class T, class Base>
class TObjectManagerBase {
public:
    virtual ~TObjectManagerBase();
    Base* Acquire();
    // Preallocate at least count objects, then return every object to the pool.
    void Reserve(unsigned int count);
    void ReleaseAll();
    // Only the no-argument update pass collects objects whose lifetime reached zero.
    void ForEach(void (Base::*function)());
    void Visit(void (Base::*function)());
    template <class First, class Second>
    void Visit(void (Base::*function)(First, Second), First first, Second second);
    template <class Arg>
    void ForEach(void (Base::*function)(Arg), Arg argument);

    CHandleManagerEx<T> pool;
    std::list<Base*> active;
};
