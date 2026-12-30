#include "input/connection_matcher.h"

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

static inline void Acquire(ControlBlock*& target, ControlBlock* const& source) {
    target = source;
    if (target) {
        _InterlockedIncrement(&target->references);
    }
}

Shared::Shared(const Shared& other) : object(other.object) {
    Acquire(control, other.control);
}

Shared& Shared::operator=(const Shared& other) {
    Shared next(other);
    std::swap(next.object, object);
    std::swap(next.control, control);
    return *this;
}

Shared Expression::Storage() const {
    return storage;
}

void Matches::SetNames(Shared names) {
    this->names = names;
}

Expression::Expression(const char* text, unsigned flags) {
    Compile(text, text + std::strlen(text), flags);
}

Expression::~Expression() {}

bool Matcher::Find() {
    return FindNext();
}

Matches::~Matches() {}

static inline bool Search(std::string::const_iterator first, std::string::const_iterator last,
                          Matches& result, const Expression& expression, unsigned flags) {
    return SearchRange(first, last, result, expression, flags, first);
}

bool Search(const std::string& text, Matches& result, const Expression& expression, unsigned flags) {
    return Search(text.begin(), text.end(), result, expression, flags);
}

}
