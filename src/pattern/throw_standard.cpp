#include "pattern/error.h"
#include "pattern/exception.h"

namespace pattern {

using namespace boost::exception_detail;

void ThrowInvalid(const std::invalid_argument& error) {
    throw WithClone(WithInfo(error));
}

void ThrowLogic(const std::logic_error& error) {
    throw WithClone(WithInfo(error));
}

void ThrowRuntime(const std::runtime_error& error) {
    throw WithClone(WithInfo(error));
}

}
