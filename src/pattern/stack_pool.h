#pragma once

#include "layout.h"

namespace pattern {

struct StackBlock {
    StackBlock* next;
    char payload[4096 - sizeof(StackBlock*)];
};

class StackLock {
    volatile long* target;
    bool acquired;

    StackLock(const StackLock&);
    StackLock& operator=(const StackLock&);

public:
    StackLock(volatile long& target, bool acquire);
    ~StackLock();
    void Acquire();
    operator const void*() const { return acquired ? this : NULL; }
};

struct StackPool {
    StackBlock* head;
    unsigned count;
    volatile long lock;

    ~StackPool();
    StackBlock* Take();
    void Return(StackBlock* block);
};

extern StackPool stack_pool;
StackBlock* TakeBlock();
void __fastcall ReturnBlock(StackBlock* block);

TH123_SIZE(StackBlock, 4096);
TH123_SIZE(StackLock, 8);
TH123_SIZE(StackPool, 12);

}
