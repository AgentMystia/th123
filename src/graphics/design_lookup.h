#pragma once

#include "graphics/design.h"

// The design determines the concrete type associated with each ID.
template <typename Element>
static __forceinline void FindElement(CDesignBase& design, Element*& object, int id) {
    CDesignBase::Index::iterator it = design.by_id.find(id);
    if (it == design.by_id.end()) {
        object = 0;
    } else {
        object = static_cast<Element*>(it->second);
    }
}
