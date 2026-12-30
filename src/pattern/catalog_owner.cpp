#include "pattern/catalog.h"

namespace pattern {

template <class T, class D>
struct CatalogOwner : ControlBlock {
    T module;
    D release;

    CatalogOwner(T module, D release) : module(module), release(release) {}
    virtual void Dispose() { release(module); }
    virtual void* Deleter(const std::type_info& type) {
        return type == typeid(D) ? &release : NULL;
    }
};

SharedCount::SharedCount(HINSTANCE__* module, void (*release)(void*)) : block(NULL) {
    try {
        block = new CatalogOwner<HINSTANCE__*, void (*)(void*)>(module, release);
    } catch (...) {
        release(module);
        throw;
    }
}

}
