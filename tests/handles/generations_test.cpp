#include "core/handle_manager_impl.h"

#include <cassert>

int main() {
    CHandleManager<unsigned> pool;
    ResourceHandle ids[48];
    unsigned* slots[48];

    // Growing the parallel arrays must not move the values in deque storage.
    for (unsigned i = 0; i < _countof(ids); ++i) {
        slots[i] = pool.Allocate(&ids[i]);
        assert(ids[i].parts.index == i && ids[i].parts.generation == i + 1);
        *slots[i] = i + 100;
    }
    for (unsigned i = 0; i < _countof(ids); ++i) {
        assert(pool.Lookup(ids[i]) == slots[i] && *slots[i] == i + 100);
    }

    // Freed positions are reclaimed in reverse order without growing either array.
    for (unsigned i = 1; i < _countof(ids); i += 2) {
        pool.Free(ids[i]);
        assert(!pool.Lookup(ids[i]));
    }
    for (int i = _countof(ids) - 1; i > 0; i -= 2) {
        ResourceHandle next;
        assert(pool.Allocate(&next) == slots[i]);
        assert(next.parts.index == i && next.parts.generation != ids[i].parts.generation);
        assert(!pool.Lookup(ids[i]) && pool.Lookup(next) == slots[i]);
        assert(pool.generations.size() == _countof(ids) && pool.entries.size() == _countof(ids));
    }
    assert(pool.free_slots.empty());

    // A generation of zero means free. Wraparound must skip it.
    pool.Free(ids[2]);
    pool.generation = 0xffff;
    ResourceHandle wrapped;
    assert(pool.Allocate(&wrapped) == slots[2]);
    assert(wrapped.parts.generation == 1 && pool.generation == 1);
    assert(pool.Lookup(wrapped) == slots[2] && !pool.Lookup(ids[2]));
    return 0;
}
