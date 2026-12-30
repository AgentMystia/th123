#include "pattern/error.h"

namespace pattern {

void __fastcall Validate(unsigned options, unsigned flags) {
    if ((flags & 0x80000) && (flags & 0x20000)) {
        std::logic_error error("Usage Error: Can't mix regular expression captures with POSIX matching rules");
        ThrowLogic(error);
    }
}

}
