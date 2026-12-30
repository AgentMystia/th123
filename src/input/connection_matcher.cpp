#include "input/connection_matcher.h"

namespace pattern {

__forceinline Matches::Matches(const Allocator& allocator)
    : captures(allocator), last_closed(0) {}

static inline const Traits* GetTraits(const Expression& expression) {
    return expression.Data()->characters.object;
}

Matcher::Matcher(Cursor first, Cursor last, Matches& output, const Expression& expression,
                 unsigned flags, Cursor base)
    : output(output), first(first), last(last), position(first), base(base),
      expression(expression), traits(GetTraits(expression)), independent(false),
      repeat(&root), root(repeat), saved_count(0) {
    Initialize(expression, flags);
}

Matcher::~Matcher() {}

static inline unsigned Options(const Expression& expression) {
    return expression.Data() ? expression.Data()->flags : 0;
}

bool SearchRange(Cursor first, Cursor last, Matches& result, const Expression& expression,
                 unsigned flags, Cursor base) {
    if (Options(expression) & kFailed) {
        return false;
    }
    Matcher matcher(first, last, result, expression, flags, base);
    return matcher.Find();
}

static inline int Status(const Expression& expression) {
    return expression.Data()->status;
}

static inline bool Invalid(const Expression& expression) {
    return expression.Data() ? Status(expression) != 0 : true;
}

static inline void AddMode(unsigned& flags, unsigned mode) {
    flags |= mode;
}

void Matcher::Initialize(const Expression& expression, unsigned flags) {
    if (Invalid(expression)) {
        std::invalid_argument error("Invalid regular expression object");
        ThrowInvalid(error);
    }

    state = NULL;
    this->flags = flags;
    SetStepLimit(0);
    unsigned options = Options(this->expression);
    ignore_case = (options & kIgnoreCase) != 0;
    if (!(this->flags & (kPerl | kPosix))) {
        if (!(options & 0x203)) {
            AddMode(this->flags, kPerl);
        } else if ((options & 0x1003) == 0x1001) {
            AddMode(this->flags, kPerl);
        } else {
            AddMode(this->flags, kPosix);
        }
    }

    // POSIX matching keeps the best result while trying other alternatives.
    if (this->flags & kPosix) {
        Matches* next = new Matches;
        Matches* old = temporary.value;
        temporary.value = next;
        delete old;
        active = temporary.value;
    } else {
        active = &output;
    }

    stack = NULL;
    stack_top = NULL;
    word_class = this->expression.Data()->word_class;
    dot_mask = 2 | (~(flags >> 6) & 1);
}

}
