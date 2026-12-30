#include "pattern/catalog.h"

namespace boost {
namespace detail {

template <class T, class D>
class sp_counted_impl_pd : public sp_counted_base {
public:
    T module;
    D release;

    sp_counted_impl_pd(T module, D release) : module(module), release(release) {}
    virtual void Dispose() { release(module); }
    virtual void* Deleter(const std::type_info& type) {
        return type == typeid(D) ? &release : NULL;
    }
};

}
}

namespace pattern {

SharedCount::SharedCount(HINSTANCE__* module, void (*release)(void*)) : block(NULL) {
    try {
        typedef boost::detail::sp_counted_impl_pd<HINSTANCE__*, void (*)(void*)> CatalogOwner;
        block = new CatalogOwner(module, release);
    } catch (...) {
        release(module);
        throw;
    }
}

}
