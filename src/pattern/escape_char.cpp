#include "pattern/compiler.h"

#include <algorithm>

namespace pattern {

int Traits::Value(char ch, int radix) const {
    int value = ch > 'f' ? -1 : ch >= 'a' ? ch - 'a' + 10 :
                ch > 'F' ? -1 : ch >= 'A' ? ch - 'A' + 10 :
                ch > '9' ? -1 : ch >= '0' ? ch - '0' : -1;
    return value < radix ? value : -1;
}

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

}
