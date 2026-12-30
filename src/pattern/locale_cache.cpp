#include "pattern/compiler.h"
#include "pattern/stack_pool.h"

namespace pattern {

volatile long locale_lock;

SharedTables FindLocaleTables(const unsigned long& locale, unsigned max_size);

SharedTables GetLocaleTables(const unsigned long& locale, unsigned max_size) {
    StackLock guard(locale_lock, true);
    if (guard) {
        return FindLocaleTables(locale, max_size);
    }
    ThrowRuntime(std::runtime_error("Error in thread safety code: could not acquire a lock"));
}

SharedTables LocaleTables(unsigned long locale) {
    return GetLocaleTables(locale, 5);
}

}
