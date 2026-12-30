#include "graphics/design.h"

// The native insertion routine takes the map and the returned iterator pair
// on the stack. A duplicate ID leaves the original object in the index.
std::pair<CDesignBase::Index::iterator, bool> __stdcall
CDesignBase::Index::Add(const value_type& entry) {
    return insert(entry);
}
