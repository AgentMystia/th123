#include "pattern/stack_pool.h"
#include <new>

namespace pattern {

StackPool stack_pool;

StackPool::~StackPool() {
    while (head) {
        StackBlock* block = head;
        head = block->next;
        ::operator delete(block);
    }
}

StackBlock* StackPool::Take() {
    StackLock guard(lock, true);
    if (head) {
        StackBlock* block = head;
        head = block->next;
        --count;
        return block;
    }
    return static_cast<StackBlock*>(::operator new(sizeof(StackBlock)));
}

void StackPool::Return(StackBlock* block) {
    StackLock guard(lock, true);
    if (count >= 16) {
        ::operator delete(block);
    } else {
        block->next = head;
        ++count;
        head = block;
    }
}

StackBlock* TakeBlock() {
    return stack_pool.Take();
}

void __fastcall ReturnBlock(StackBlock* block) {
    stack_pool.Return(block);
}

}
