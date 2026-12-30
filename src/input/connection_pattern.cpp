#include "input/connection_steps.h"
#include "input/connection_compiled.h"
#include "pattern/error.h"

#include <cstring>
#include <new>

namespace pattern {

Shared::~Shared() {}

Shared::Shared(const Shared& other) : object(other.object), count(other.count) {}

Shared& Shared::operator=(const Shared& other) {
    Shared next(other);
    std::swap(next.object, object);
    std::swap(next.count.block, count.block);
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

Shared::Shared(CompiledProgram* program) : object(program), count(program) {
    EnableOwner(this, program, program);
}

Expression& Expression::Compile(const char* first, const char* last, unsigned flags) {
    // Keep the current expression alive until the new parse succeeds.
    Shared next;
    if (!Data()) {
        next = Shared(new CompiledProgram());
    } else {
        next = Shared(new CompiledProgram(Data()->characters));
    }
    static_cast<CompiledProgram*>(next.object)->Parse(first, last, flags);
    std::swap(storage.object, next.object);
    std::swap(storage.count.block, next.count.block);
    return *this;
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

// The name table is the leading base of the compiled expression. It
// shares the same address and the same reference count as the program.
struct NamesTag {};

Shared SelectNames(Shared storage, const NamesTag&) {
    const Shared& names = storage;
    return names;
}

Shared CaptureNames(Shared storage) {
    return SelectNames(storage, NamesTag());
}

const Matcher::StartMethod starts[7] = {
    &Matcher::SearchFromStart,
    &Matcher::SearchWord,
    &Matcher::SearchLine,
    &Matcher::SearchBuffer,
    &Matcher::TryMatch,
    &Matcher::Unsupported,
    &Matcher::Unsupported
};

bool Matcher::Unsupported() {
    return false;
}

struct StackGuard {
    StackBlock*& stack;

    StackGuard(StackBlock*& stack, unsigned*& top) : stack(stack) {
        stack = TakeBlock();
        top = reinterpret_cast<unsigned*>(stack + 1) - 1;
        new (top) unsigned(0);
    }

    ~StackGuard() {
        ReturnBlock(stack);
        stack = NULL;
    }
};

static inline unsigned Captures(const Expression& expression) {
    unsigned count;
    if (expression.Data()) {
        count = expression.Data()->capture_count;
    } else {
        count = 0;
    }
    return count;
}

static inline unsigned Options(const Expression& expression) {
    return expression.Data() ? expression.Data()->flags : 0;
}

bool Matcher::Unwind(bool matched) {
    unwinding = matched;
    bool more;
    do {
        UnwindMethod method = unwind_methods[*stack_top];
        more = (this->*method)(unwinding);
    } while (more);
    return state ? true : false;
}

bool Matcher::FindNext() {
    StackGuard guard(stack, stack_top);
    blocks_left = 1024;
    try {
        steps = 0;
        if (!(flags & kInitialized)) {
            prefix = position = first;
            state = expression.Data()->first_state;
            active->Reset(flags & kNoGroups ? 1 : Captures(expression), first, last);
            active->SetBase(first);
            active->SetNames(CaptureNames(expression.Storage()));
            flags |= kInitialized;
        } else {
            const Capture& previous = output.At(0);
            position = previous.last;
            prefix = previous.last;
            // Keep the prefix at the old end when stepping past an empty match.
            if (!(flags & kNotEmpty) && !output.Length()) {
                if (position == last) {
                    return false;
                }
                ++position;
            }
            active->Reset(flags & kNoGroups ? 1 : Captures(expression), prefix, last);
        }
        if (flags & kPosix) {
            output.Reset(Captures(expression), first, last);
            output.SetBase(first);
        }
        Validate(Options(expression), flags);
        unsigned method = flags & kContinuous ? 4 : expression.Data()->restart;
        return (this->*starts[method])();
    } catch (...) {
        while (Unwind(true)) {
        }
        throw;
    }
}

bool Matcher::MatchStates() {
    unsigned* stop = stack_top - 1;
    if (stop < reinterpret_cast<unsigned*>(stack)) {
        ExtendStack();
        stop = stack_top - 1;
    }
    new (stop) unsigned(2);
    stack_top = stop;
    do {
        while (state) {
            StartMethod method = state_methods[state->type];
            ++steps;
            if (!(this->*method)()) {
                if (steps > max_steps) {
                    MatchError(*traits, 12);
                }
                if ((flags & kAllowPartial) && position == last && position != prefix) {
                    partial_match = true;
                }
                bool more = Unwind(false);
                if ((flags & kAllowPartial) && position == last && position != prefix) {
                    partial_match = true;
                }
                if (!more) {
                    return unwinding;
                }
            }
        }
    } while (Unwind(true));
    return unwinding;
}

}
