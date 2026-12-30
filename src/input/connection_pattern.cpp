#include "input/connection_pattern.h"

#include <cstring>
#include <intrin.h>

namespace pattern {

inline void ControlBlock::Release() {
    if (!_InterlockedDecrement(&references)) {
        Dispose();
        if (!_InterlockedDecrement(&weak_references)) {
            Destroy();
        }
    }
}

Shared::~Shared() {
    if (control) {
        control->Release();
    }
}

Expression::Expression(const char* text, unsigned flags) {
    Compile(text, text + std::strlen(text), flags);
}

Expression::~Expression() {}

Matches::Matches(const Allocator& allocator)
    : captures(allocator), last_closed(0) {}

Matches::~Matches() {}

static inline bool Search(std::string::const_iterator first, std::string::const_iterator last,
                          Matches& result, const Expression& expression, unsigned flags) {
    return SearchRange(first, last, result, expression, flags, first);
}

bool Search(const std::string& text, Matches& result, const Expression& expression, unsigned flags) {
    return Search(text.begin(), text.end(), result, expression, flags);
}

}
