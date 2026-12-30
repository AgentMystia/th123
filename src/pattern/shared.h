#pragma once

#include <intrin.h>
#include <cstddef>
#include <typeinfo>

namespace pattern {

// Dispose the payload at the last strong reference. The implicit weak
// reference pins the control block until disposal has returned.
struct ControlBlock {
    ControlBlock() : references(1), weak_references(1) {}
    virtual ~ControlBlock() {}
    virtual void Dispose() = 0;
    virtual void Destroy() { delete this; }
    virtual void* Deleter(const std::type_info&) = 0;

    long references;
    long weak_references;

    void Release();
};

struct CompiledProgram;
struct Traits;

struct SharedCount {
    ControlBlock* block;

    SharedCount() : block(NULL) {}
    SharedCount(const SharedCount& other);
    explicit SharedCount(CompiledProgram* program);
    explicit SharedCount(Traits* traits);
    ~SharedCount();

private:
    SharedCount& operator=(const SharedCount&);
};

inline void ControlBlock::Release() {
    if (!_InterlockedDecrement(&references)) {
        Dispose();
        if (!_InterlockedDecrement(&weak_references)) {
            Destroy();
        }
    }
}

inline SharedCount::~SharedCount() {
    if (block) {
        block->Release();
    }
}

inline SharedCount::SharedCount(const SharedCount& other) : block(other.block) {
    if (block) {
        _InterlockedIncrement(&block->references);
    }
}

}
