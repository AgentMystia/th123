#include "pattern/compiler.h"

namespace pattern {

CharacterPair Compiler::ReadSetCharacter(const CharacterSet& set) {
    char ch = *current;
    CharacterPair pair(0);
    switch (traits->EscapeSyntax(ch)) {
    case kMinus:
        if (!set.empty) {
            if (++current == last || traits->EscapeSyntax(*current) != kCloseSet) {
                Fail(11, current - first);
                return CharacterPair(0);
            }
            --current;
        }
        return CharacterPair(*current++);
    case kEscape:
        if (program->flags & 0x10000) {
            pair = *current++;
        } else {
            ++current;
            pair = EscapeChar();
        }
        break;
    case kOpenSet: {
        if (last == ++current) {
            Fail(3, current - first);
            return CharacterPair(0);
        }
        const unsigned char type = traits->EscapeSyntax(*current);
        if (type != kPeriod) {
            --current;
            return CharacterPair(*current++);
        }
        const char* begin = ++current;
        if (last == current || last == ++current) {
            Fail(3, begin - first);
            return CharacterPair(0);
        }
        while (current != last && traits->EscapeSyntax(*current) != type) {
            ++current;
        }
        const char* end = current;
        if (last == current || last == ++current ||
                traits->EscapeSyntax(*current) != kCloseSet) {
            Fail(3, begin - first);
            return CharacterPair(0);
        }
        ++current;
        std::string name = traits->LookupCollatingName(begin, end);
        if (name.empty() || name.size() > 2) {
            Fail(3, begin - first);
            return CharacterPair(0);
        }
        pair.first = name[0];
        if (name.size() > 1) {
            pair.second = name[1];
        } else {
            pair.second = 0;
        }
        return pair;
    }
    default:
        pair = CharacterPair(*current++);
    }
    return pair;
}

}
