#include "input/connection_compiled.h"
#include "pattern/compiler.h"

namespace pattern {

// These managed types do not keep a weak pointer to their own control block.
void EnableOwner(const void* owner, const void* object, ...) throw() {}

template <class T>
inline void DeleteObject(T* object) {
    delete object;
}

template <class T>
struct Owner : ControlBlock {
    T* object;
    explicit Owner(T* object) : object(object) {}
    virtual void Dispose() { DeleteObject(object); }
    virtual void* Deleter(const std::type_info&) { return NULL; }
};

SharedCount::SharedCount(CompiledProgram* program) : block(NULL) {
    try {
        block = new Owner<CompiledProgram>(program);
    } catch (...) {
        DeleteObject(program);
        throw;
    }
}

SharedCount::SharedCount(Traits* traits) : block(NULL) {
    try {
        block = new Owner<Traits>(traits);
    } catch (...) {
        DeleteObject(traits);
        throw;
    }
}

}
