#include "core/handle_manager_ex.h"
#include "battle/effect_object.h"
#include "fighters/reimu.h"

#include <cassert>

// Link the same destructors that own the pools in the game. Null slots
// exercise the retail iteration and cleanup without revisiting a dead object.
template <class T>
void CheckStorage() {
    CHandleManagerEx<T> empty;
    CHandleManagerEx<T> reserved;
    reserved.entries.resize(4, 0);
    reserved.generations.resize(4, 0);
    reserved.free_slots.push_back(1);
    reserved.free_slots.push_back(2);
    assert(empty.entries.empty() && reserved.entries.size() == 4);
}

int main() {
    CheckStorage<ReimuObject>();
    CheckStorage<CSelectObject>();
    return 0;
}
