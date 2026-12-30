#include "input/connection_compiled.h"
#include "pattern/compiler.h"
#include "pattern/owner.h"

namespace pattern {

// These managed types do not keep a weak pointer to their own control block.
void EnableOwner(const void* owner, const void* object, ...) throw() {}

SharedCount::SharedCount(CompiledProgram* program) : block(NULL) {
    try {
        block = new boost::detail::sp_counted_impl_p<CompiledProgram>(program);
    } catch (...) {
        DeleteObject(program);
        throw;
    }
}

SharedCount::SharedCount(Traits* traits) : block(NULL) {
    try {
        block = new boost::detail::sp_counted_impl_p<Traits>(traits);
    } catch (...) {
        DeleteObject(traits);
        throw;
    }
}

}
