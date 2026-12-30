#pragma once

#include "layout.h"
#include <stddef.h>

namespace boost {

namespace exception_detail {

// The exception copies use the two reference-counting slots.
struct error_info_container {
    virtual void Unknown00() = 0;
    virtual void Unknown04() = 0;
    virtual void Unknown08() = 0;
    virtual void AddRef() = 0;
    virtual void Release() = 0;
};

struct info_ptr {
    error_info_container* value;

    info_ptr() : value(NULL) {}
    info_ptr(const info_ptr& other) : value(other.value) {
        if (value) {
            value->AddRef();
        }
    }
    ~info_ptr() {
        if (value) {
            value->Release();
        }
    }
    info_ptr& operator=(const info_ptr& other) {
        error_info_container* next = other.value;
        if (value) {
            value->Release();
        }
        value = next;
        if (value) {
            value->AddRef();
        }
        return *this;
    }
};

class clone_base {
public:
    virtual clone_base* Clone() const = 0;
    virtual void Rethrow() const = 0;
    virtual ~clone_base() throw() {}
};

}

class exception {
public:
    exception() : function(NULL), file(NULL), line(-1) {}
    virtual ~exception() throw() = 0;

    exception_detail::info_ptr info;
    const char* function;
    const char* file;
    int line;
};

inline exception::~exception() throw() {}

TH123_SIZE(exception, 0x14);

namespace exception_detail {

template<class Error>
struct error_info_injector : Error, exception {
    explicit error_info_injector(const Error& error) : Error(error) {}
    virtual ~error_info_injector() throw() {}
};

template<class Error>
class clone_impl : public Error, public clone_base {
public:
    explicit clone_impl(const Error& error) : Error(error) {
        exception::operator=(error);
    }
    virtual ~clone_impl() throw() {}
    virtual clone_base* Clone() const { return new clone_impl(*this); }
    virtual void Rethrow() const { throw *this; }
};

template<class Error>
error_info_injector<Error> WithInfo(const Error& error) {
    return error_info_injector<Error>(error);
}

template<class Error>
clone_impl<Error> WithClone(const Error& error) {
    return clone_impl<Error>(error);
}

}

}
