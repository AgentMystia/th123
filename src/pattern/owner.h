#pragma once

#include "pattern/shared.h"

namespace pattern {

template <class T>
inline void DeleteObject(T* object) {
    delete object;
}

}

namespace boost {
namespace detail {

template <class T>
class sp_counted_impl_p : public sp_counted_base {
public:
    T* object;
    explicit sp_counted_impl_p(T* object) : object(object) {}
    virtual void Dispose() { pattern::DeleteObject(object); }
    virtual void* Deleter(const std::type_info&) { return NULL; }
};

}
}
