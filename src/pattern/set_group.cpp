#include "pattern/compiler.h"

namespace pattern {

bool Compiler::ParseSetGroup(CharacterSet& set) {
    if (last == ++current) {
        Fail(7, current - first);
        return false;
    }
    switch (traits->EscapeSyntax(*current)) {
    case kPeriod:
        // The range reader consumes the whole collating element, including "[.".
        --current;
        ParseRange(set);
        return true;
    case kColon: {
        if ((program->flags & 0x103) == 0x101) {
            --current;
            ParseRange(set);
            return true;
        }
        if (last == ++current) {
            Fail(7, current - first);
            return false;
        }
        const char* begin = current;
        if (last == ++current) {
            Fail(7, current - first);
            return false;
        }
        while (current != last && traits->EscapeSyntax(*current) != kColon) {
            ++current;
        }
        if (last == current) {
            Fail(7, current - first);
            return false;
        }
        const char* end = current;
        if (last == ++current || traits->EscapeSyntax(*current) != kCloseSet) {
            Fail(7, current - first);
            return false;
        }
        bool negate = false;
        if (traits->EscapeSyntax(*begin) == kCaret) {
            ++begin;
            negate = true;
        }
        unsigned mask = traits->tables->LookupClass(begin, end);
        if (!mask) {
            if (set.empty && end - begin == 1 && ++current != last &&
                    traits->EscapeSyntax(*current) == kCloseSet) {
                if (traits->EscapeSyntax(*begin) == kOpenAngle) {
                    ++current;
                    Append(kWordStart, sizeof(State));
                    return false;
                }
                if (traits->EscapeSyntax(*begin) == kCloseAngle) {
                    ++current;
                    Append(kWordEnd, sizeof(State));
                    return false;
                }
            }
            Fail(4, begin - first);
            return false;
        }
        set.empty = false;
        if (!negate) {
            set.classes |= mask;
        } else {
            set.excluded |= mask;
        }
        ++current;
        break;
    }
    case kEquals: {
        if (last == ++current) {
            Fail(7, current - first);
            return false;
        }
        const char* begin = current;
        if (last == ++current) {
            Fail(7, current - first);
            return false;
        }
        while (current != last && traits->EscapeSyntax(*current) != kEquals) {
            ++current;
        }
        if (last == current) {
            Fail(7, current - first);
            return false;
        }
        const char* end = current;
        if (last == ++current || traits->EscapeSyntax(*current) != kCloseSet) {
            Fail(7, current - first);
            return false;
        }
        std::string name = traits->LookupCollatingName(begin, end);
        if (name.empty() || name.size() > 2) {
            Fail(3, begin - first);
            return false;
        }
        CharacterPair entry;
        entry.first = name[0];
        entry.second = name.size() > 1 ? name[1] : 0;
        set.AddEquivalent(entry);
        ++current;
        break;
    }
    default:
        --current;
        ParseRange(set);
        return true;
    }
    return true;
}

}
