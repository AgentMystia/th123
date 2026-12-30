#include "pattern/stack_pool.h"
#include <windows.h>

namespace pattern {

StackLock::StackLock(volatile long& target, bool acquire)
    : target(&target), acquired(false) {
    if (acquire) {
        Acquire();
    }
}

StackLock::~StackLock() {
    if (acquired) {
        InterlockedExchange(target, 0);
        acquired = false;
    }
}

void StackLock::Acquire() {
    if (!acquired) {
        while (InterlockedCompareExchange(target, 1, 0)) {
            Sleep(0);
        }
        acquired = true;
    }
}

}
