#include "pattern/compiler.h"

namespace pattern {

bool Compiler::ParseBasicEscape() {
    bool ok = true;
    ++current;
    switch (traits->EscapeSyntax(*current)) {
    case kOpenGroup:
        return ParseGroup();
    case kPlus:
        if (program->flags & 0x400) {
            ++current;
            return Repeat(1, ~0u);
        }
        return ParseLiteral();
    case kQuestion:
        if (program->flags & 0x400) {
            ++current;
            return Repeat(0, 1);
        }
        return ParseLiteral();
    case kOpenBrace:
        if (program->flags & 0x200) {
            return ParseLiteral();
        }
        ++current;
        return ParseInterval(true);
    case kCloseBrace:
        if (program->flags & 0x200) {
            return ParseLiteral();
        }
        Fail(9, current - first);
        return false;
    case kCloseGroup:
        return false;
    case kPipe:
        if (program->flags & 0x800) {
            return AddAlternate();
        }
        ok = ParseLiteral();
        break;
    case kDigit:
        return ParseBackReference();
    case kBufferBegin:
        if (program->flags & 0x1000) {
            ++current;
            Append(kBufferStart, sizeof(State));
        } else {
            ok = ParseLiteral();
        }
        break;
    case kQuote:
        if (program->flags & 0x1000) {
            ++current;
            Append(kBufferEnd, sizeof(State));
        } else {
            ok = ParseLiteral();
        }
        break;
    case kBackspace:
        if (program->flags & 0x1000) {
            ++current;
            Append(kBoundary, sizeof(State));
        } else {
            ok = ParseLiteral();
        }
        break;
    case kNotBoundary:
        if (program->flags & 0x1000) {
            ++current;
            Append(kInsideWord, sizeof(State));
        } else {
            ok = ParseLiteral();
        }
        break;
    case kOpenAngle:
        if (program->flags & 0x1000) {
            ++current;
            Append(kWordStart, sizeof(State));
        } else {
            ok = ParseLiteral();
        }
        break;
    case kCloseAngle:
        if (program->flags & 0x1000) {
            ++current;
            Append(kWordEnd, sizeof(State));
        } else {
            ok = ParseLiteral();
        }
        break;
    default:
        if (program->flags & 0x1000) {
            bool negate = true;
            switch (*current) {
            case 'w':
                negate = false;
                // Fall through.
            case 'W': {
                CharacterSet set;
                if (negate) {
                    set.negated = true;
                }
                set.classes |= word_mask;
                set.empty = false;
                if (!AppendSet(set)) {
                    Fail(4, current - first);
                    return false;
                }
                ++current;
                return true;
            }
            case 's':
                negate = false;
                // Fall through.
            case 'S':
                return ParseEmacsClass(negate);
            case 'c':
            case 'C':
                Fail(5, current - first);
                return false;
            }
        }
        ok = ParseLiteral();
    }
    return ok;
}

}
