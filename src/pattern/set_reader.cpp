#include "pattern/compiler.h"

namespace pattern {

State* Compiler::AppendSet(const CharacterSet& set) {
    return set.has_pairs ? AppendLongSet(set, NULL) : AppendSmallSet(set, NULL);
}

bool Compiler::ParseSet() {
    if (++current == last) {
        Fail(7, current - first);
        return false;
    }
    CharacterSet set;
    const char* start = current;
    // A closing bracket in the first member position stands for itself.
    const char* first_member = current;
    while (current != last) {
        switch (SyntaxOf(*current)) {
        case kCaret:
            if (current == start) {
                set.negated = true;
                first_member = ++current;
            } else {
                ParseRange(set);
            }
            break;
        case kCloseSet:
            if (current != first_member) {
                ++current;
                if (!AppendSet(set)) {
                    Fail(11, current - first);
                    return false;
                }
                return true;
            }
            ParseRange(set);
            break;
        case kOpenSet:
            if (!ParseSetGroup(set)) {
                return true;
            }
            break;
        case kEscape: {
            ++current;
            unsigned char code = traits->EscapeSyntax(*current);
            if (code == kClass) {
                unsigned mask = traits->tables->LookupClass(current, current + 1);
                if (mask) {
                    set.classes |= mask;
                    set.empty = false;
                    ++current;
                    break;
                }
            } else if (code == kNotClass) {
                unsigned mask = traits->tables->LookupClass(current, current + 1);
                if (mask) {
                    set.excluded |= mask;
                    set.empty = false;
                    ++current;
                    break;
                }
            }
            --current;
            ParseRange(set);
            break;
        }
        default:
            ParseRange(set);
        }
    }
    return current != last;
}

}
