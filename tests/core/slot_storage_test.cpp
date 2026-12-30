#include "core/handle_manager_ex_impl.h"
#include "core/slot_storage.h"

#include <cassert>

namespace {

int created;
int destroyed;

struct Item {
    Item() : order(++created) {}
    virtual ~Item() {
        assert(order > 0);
        order = 0;
        ++destroyed;
    }
    int order;
};

void TestMixedSlots() {
    CHandleManagerEx<Item> pool;
    ResourceHandle first, second, third;
    Item* original = pool.Allocate(&first);
    Item* live = pool.Allocate(&second);
    assert(created == 2 && !destroyed);
    pool.Free(first);
    assert(destroyed == 1 && !pool.Lookup(first));
    assert(pool.Lookup(second) == live);
    assert(pool.Allocate(&third) == original);
    assert(third.parts.index == first.parts.index);
    assert(third.parts.generation != first.parts.generation);
    assert(pool.Lookup(third)->order == 3);
    pool.Free(first);
    assert(destroyed == 1 && pool.Lookup(third));
    pool.Free(second);
    assert(destroyed == 2 && !pool.Lookup(second));
    // One object is live. Its neighbour was already destroyed by Free.
}

void TestRetiredSlots() {
    CHandleManagerEx<Item> pool;
    ResourceHandle handles[3];
    for (int i = 0; i < 3; ++i) {
        pool.Allocate(&handles[i]);
    }
    for (int i = 2; i >= 0; --i) {
        pool.Free(handles[i]);
    }
    assert(destroyed == 6);
}

} // namespace

int main() {
    TestMixedSlots();
    assert(created == 3 && destroyed == 3);
    TestRetiredSlots();
    assert(created == 6 && destroyed == 6);
    return 0;
}
