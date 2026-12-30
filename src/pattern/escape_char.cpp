#include "pattern/compiler.h"

#include <algorithm>
#include <string.h>

using namespace pattern;

int Traits::Value(char ch, int radix) const {
    int value = ch > 'f' ? -1 : ch >= 'a' ? ch - 'a' + 10 :
                ch > 'F' ? -1 : ch >= 'A' ? ch - 'A' + 10 :
                ch > '9' ? -1 : ch >= '0' ? ch - '0' : -1;
    return value < radix ? value : -1;
}

namespace pattern {

int ReadInteger(const char*& first, const char* last, int radix, const Traits& traits) {
    // The caller supplies a readable sentinel at last.
    int digit = traits.Value(*first, radix);
    if (first == last || digit < 0 || digit >= radix) {
        return -1;
    }
    int value = 0;
    while (first != last) {
        digit = traits.Value(*first, radix);
        if (digit < 0) {
            break;
        }
        value *= radix;
        value += digit;
        ++first;
    }
    return value;
}

char Compiler::EscapeChar() {
    if (current == last) {
        Fail(5, current - first);
        return 0;
    }
    char ch = *current;
    switch (traits->EscapeSyntax(ch)) {
    case kBell:
        ch = '\a';
        break;
    case kEscapeChar:
        ch = 0x1b;
        break;
    case kFormFeed:
        ch = '\f';
        break;
    case kLineFeed:
        ch = '\n';
        break;
    case kCarriageReturn:
        ch = '\r';
        break;
    case kTab:
        ch = '\t';
        break;
    case kVerticalTab:
        ch = '\v';
        break;
    case kBackspace:
        ch = '\b';
        break;
    case kControl:
        if (++current == last) {
            Fail(5, current - first);
            return 0;
        }
        ch = *current % 32;
        break;
    case kHex: {
        if (++current == last) {
            Fail(5, current - first);
            return 0;
        }
        if (traits->EscapeSyntax(*current) == kOpenBrace) {
            if (++current == last) {
                Fail(5, current - first);
                return 0;
            }
            int value = traits->Read(current, last, 16);
            if (current == last || value < 0 || value > 127 ||
                    traits->EscapeSyntax(*current) != kCloseBrace) {
                Fail(10, current - first);
                return 0;
            }
            ++current;
            return static_cast<char>(value);
        }
        int value = traits->Read(current, current + (std::min)(2, last - current), 16);
        if (value < 0 || (value & ~0xff)) {
            Fail(5, current - first);
            return 0;
        }
        return static_cast<char>(value);
    }
    case kDigit: {
        // An octal escape must start with zero. Count that zero in the four digits.
        const int limit = (std::min)(last - current, 4);
        const char* cursor = current;
        const char* end = cursor + 1;
        if (ReadInteger(cursor, end, 8, *traits)) {
            Fail(5, current - first);
            return 0;
        }
        int value = traits->Read(current, current + limit, 8);
        if (value < 0) {
            Fail(5, current - first);
            return 0;
        }
        return static_cast<char>(value);
    }
    case kNamedChar:
        if (++current == last) {
            Fail(5, current - first);
            return 0;
        }
        if (traits->EscapeSyntax(*current) == kOpenBrace) {
            const char* start = current;
            while (current != last && traits->EscapeSyntax(*current) != kCloseBrace) {
                ++current;
            }
            if (current == last) {
                Fail(5, current - first);
                return 0;
            }
            std::string name = traits->LookupCollatingName(++start, current++);
            if (name.empty()) {
                Fail(3, current - first);
                return 0;
            }
            if (name.size() == 1) {
                return name[0];
            }
        }
        Fail(5, current - first);
        return 0;
    }
    ++current;
    return ch;
}

bool Compiler::ParseBackReference() {
    const char* cursor = current;
    const char* end = cursor + 1;
    int index = ReadInteger(cursor, end, 10, *traits);
    if (index && ((program->flags & 3) || !(program->flags & 0x100))) {
        if (index > 0 && (closed_groups & (1u << (index - 1)))) {
            current = cursor;
            BackReference* reference =
                static_cast<BackReference*>(Append(kBackReference, sizeof(BackReference)));
            reference->index = index;
            reference->ignore_case = (program->flags & 0x100000) != 0;
            return true;
        }
        Fail(6, current - last);
        return false;
    }
    char value = EscapeChar();
    AppendLiteral(value);
    return true;
}
static __forceinline unsigned ReadClassMask(const Traits& traits,
                                            const char* first, const char* last) {
    const CharacterTables* tables = traits.tables;
    return tables->LookupClass(first, last);
}

bool Compiler::ParseEscape() {
    ++current;
    bool negate = false;
    switch (traits->EscapeSyntax(*current)) {
    case kNotClass:
        negate = true;
        // Fall through.
    case kClass: {
    read_class:
        unsigned mask = ReadClassMask(*traits, current, current + 1);
        if (mask) {
            CharacterSet set;
            if (negate) {
                set.negated = true;
            }
            set.classes |= mask;
            set.empty = false;
            if (!AppendSet(set)) {
                Fail(4, current - first);
                return false;
            }
            ++current;
            return true;
        }
        break;
    }
    case kDigit:
        return ParseBackReference();
    case kOpenAngle:
        ++current;
        Append(kWordStart, sizeof(State));
        return true;
    case kCloseAngle:
        ++current;
        Append(kWordEnd, sizeof(State));
        return true;
    case kBufferBegin:
        ++current;
        Append(kBufferStart, sizeof(State));
        return true;
    case kQuote:
        ++current;
        Append(kBufferEnd, sizeof(State));
        return true;
    case kBackspace:
        ++current;
        Append(kBoundary, sizeof(State));
        return true;
    case kNotBoundary:
        ++current;
        Append(kInsideWord, sizeof(State));
        return true;
    case kSoftBufferEnd:
        ++current;
        Append(kSoftEnd, sizeof(State));
        return true;
    case kBeginQuote:
        return ParseQuoted();
    case kByte:
        return ParseDot();
    case kCluster:
        ++current;
        Append(kGrapheme, sizeof(State));
        return true;
    case kSearchStart:
        ++current;
        Append(kRestart, sizeof(State));
        return true;
    case kNotProperty:
        negate = true;
        // Fall through.
    case kProperty: {
        if (++current == last) {
            Fail(5, current - first);
            return false;
        }
        unsigned mask;
        if (traits->EscapeSyntax(*current) == kOpenBrace) {
            const char* start = current;
            while (current != last && traits->EscapeSyntax(*current) != kCloseBrace) {
                ++current;
            }
            if (current == last) {
                Fail(5, current - first);
                return false;
            }
            mask = ReadClassMask(*traits, ++start, current++);
        } else {
            mask = ReadClassMask(*traits, current, current + 1);
            ++current;
        }
        if (mask) {
            CharacterSet set;
            if (negate) {
                set.negated = true;
            }
            set.classes |= mask;
            set.empty = false;
            if (!AppendSet(set)) {
                Fail(4, current - first);
                return false;
            }
            return true;
        }
        Fail(4, current - first);
        return false;
    }
    case kResetStart:
        if (!(program->flags & 0x203)) {
            BackReference* state =
                static_cast<BackReference*>(Append(kStart, sizeof(BackReference)));
            state->index = -5;
            state->ignore_case = (program->flags & 0x100000) != 0;
            program->states.Align();
            ++current;
            return true;
        }
        goto read_class;
    case kLineBreak:
        if (!(program->flags & 0x203)) {
            // Parse the non-backtracking CRLF alternative using the current grammar.
            const char* saved = current;
            const char* end = last;
            const char* start = first;
            first = current = "(?>\r\n?|[\n\v\f\x85])";
            last = first + strlen(first);
            bool ok = ParseSequence();
            current = saved + 1;
            last = end;
            first = start;
            return ok;
        }
        goto read_class;
    case kGroupReference:
        if (!(program->flags & 0x203)) {
            bool braces = false;
            if (++current == last) {
                Fail(5, current - first);
                return false;
            }
            if (SyntaxOf(*current) == kOpenBrace) {
                if (++current == last) {
                    Fail(5, current - first);
                    return false;
                }
                braces = true;
            }
            bool relative = *current == '-';
            if (relative && ++current == last) {
                Fail(5, current - first);
                return false;
            }
            const char* cursor = current;
            int index = ReadInteger(cursor, last, 10, *traits);
            if (index < 0) {
                const char* start = current;
                while (current != last && SyntaxOf(*current) != kCloseBrace) {
                    ++current;
                }
                index = program->Resolve(start, current);
                cursor = current;
            }
            if (relative) {
                index = captures - index + 1;
            }
            if (index <= 0 || !(closed_groups & (1u << (index - 1)))) {
                Fail(6, current - last);
                return false;
            }
            current = cursor;
            BackReference* state =
                static_cast<BackReference*>(Append(kBackReference, sizeof(BackReference)));
            state->index = index;
            state->ignore_case = (program->flags & 0x100000) != 0;
            current = cursor;
            if (braces) {
                if (current == last || SyntaxOf(*current) != kCloseBrace) {
                    Fail(5, current - first);
                    return false;
                }
                ++current;
            }
            return true;
        }
        goto read_class;
    case kVerticalTab:
        if (!(program->flags & 0x203)) {
            goto read_class;
        }
        break;
    }
    AppendLiteral(EscapeChar());
    return true;
}

}
