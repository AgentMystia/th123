#pragma once

#include "pattern/types.h"

#include <intrin.h>
#include <cstddef>
#include <typeinfo>

struct HINSTANCE__;

namespace boost {
namespace detail {

// Dispose the payload at the last strong reference. The implicit weak
// reference pins the control block until disposal has returned.
class sp_counted_base {
public:
    sp_counted_base() : references(1), weak_references(1) {}
    virtual ~sp_counted_base() {}
    virtual void Dispose() = 0;
    virtual void Destroy() { delete this; }
    virtual void* Deleter(const std::type_info&) = 0;

    long references;
    long weak_references;

    void Release();
};

inline void sp_counted_base::Release() {
    if (!_InterlockedDecrement(&references)) {
        Dispose();
        if (!_InterlockedDecrement(&weak_references)) {
            Destroy();
        }
    }
}

}
}

namespace pattern {

struct SharedCount {
    ControlBlock* block;

    SharedCount() : block(NULL) {}
    SharedCount(const SharedCount& other);
    explicit SharedCount(CompiledProgram* program);
    explicit SharedCount(Traits* traits);
    explicit SharedCount(CharacterTables* tables);
    SharedCount(HINSTANCE__* module, void (*release)(void*));
    ~SharedCount();

    // Other owners may concurrently adjust the count with Interlocked operations.
    long UseCount() const {
        const volatile ControlBlock* owner = block;
        return owner ? owner->references : 0;
    }

private:
    SharedCount& operator=(const SharedCount&);
};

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
