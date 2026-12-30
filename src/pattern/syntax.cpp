#include "pattern/compiler.h"

namespace pattern {

bool Compiler::ParseBasic() {
    switch (SyntaxOf(*current)) {
    case kEscape:
        return ParseBasicEscape();
    case kPeriod:
        return ParseDot();
    case kCaret:
        ++current;
        Append(kLineStart, sizeof(State));
        return true;
    case kDollar:
        ++current;
        Append(kLineEnd, sizeof(State));
        return true;
    case kStar:
        if (!previous || previous->type == kLineStart) {
            return ParseLiteral();
        }
        ++current;
        return Repeat(0, ~0u);
    case kPlus:
        if (!previous || previous->type == kLineStart || !(program->flags & 0x1000)) {
            return ParseLiteral();
        }
        ++current;
        return Repeat(1, ~0u);
    case kQuestion:
        if (!previous || previous->type == kLineStart || !(program->flags & 0x1000)) {
            return ParseLiteral();
        }
        ++current;
        return Repeat(0, 1);
    case kOpenSet:
        return ParseSet();
    case kNewline:
        return program->flags & 0x20000 ? AddAlternate() : ParseLiteral();
    default:
        if ((program->flags & 0xa03) != 0x800 || !traits->IsClass(*current, space_mask)) {
            AppendLiteral(*current);
        }
        ++current;
        return true;
    }
}

static inline bool IsLineBreak(char c) {
    return c == '\n' || c == '\r' || c == '\f';
}

bool Compiler::ParsePerl() {
    switch (SyntaxOf(*current)) {
    case kOpenGroup:
        return ParseGroup();
    case kCloseGroup:
        return false;
    case kEscape:
        return ParseEscape();
    case kPeriod:
        return ParseDot();
    case kCaret:
        ++current;
        Append(program->flags & 0x400 ? kBufferStart : kLineStart, sizeof(State));
        break;
    case kDollar:
        ++current;
        Append(program->flags & 0x400 ? kBufferEnd : kLineEnd, sizeof(State));
        break;
    case kStar:
        if (current == first) {
            Fail(13, 0);
            return false;
        }
        ++current;
        return Repeat(0, ~0u);
    case kQuestion:
        if (current == first) {
            Fail(13, 0);
            return false;
        }
        ++current;
        return Repeat(0, 1);
    case kPlus:
        if (current == first) {
            Fail(13, 0);
            return false;
        }
        ++current;
        return Repeat(1, ~0u);
    case kOpenBrace:
        ++current;
        return ParseInterval(false);
    case kCloseBrace:
        Fail(9, current - last);
        return false;
    case kPipe:
        return AddAlternate();
    case kOpenSet:
        return ParseSet();
    case kNewline:
        return program->flags & 0x20000 ? AddAlternate() : ParseLiteral();
    case kComment:
        if ((program->flags & 0xa00) == 0x800) {
            while (current != last && !IsLineBreak(*current++)) {}
            break;
        }
        // Fall through when comments are disabled.
    default:
        if ((program->flags & 0xa03) != 0x800 || !traits->IsClass(*current, space_mask)) {
            AppendLiteral(*current);
        }
        ++current;
        break;
    }
    return true;
}

}
