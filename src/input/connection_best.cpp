#include "input/connection_matcher.h"
#include <iterator>

namespace pattern {

Matches::Iterator Matches::Begin() {
    return captures.size() > 2 ? captures.begin() + 2 : captures.end();
}

unsigned Matches::Size() const {
    return captures.size() < 2 ? 0 : captures.size() - 2;
}

void __fastcall Matches::KeepBest(Matches& other) {
    Iterator current;
    Iterator next;
    current = Begin();
    next = other.Begin();
    const Cursor end = At(-2).last;
    const Cursor first = current->first == end ? At(-1).first : At(0).first;
    int length = 0;
    int next_length = 0;
    int offset = 0;
    int next_offset = 0;
    unsigned i = 0;
    // VC8 shares the checked iterator dereference and arrow at 00838740.
    for (; i < Size(); ++i, ++current, ++next) {
        // An absent group and an empty match at the end share the same bounds.
        if (current->first == end) {
            if (next->first != end) {
                offset = 1;
                next_offset = 0;
                break;
            }
            if (current->matched == false && next->matched == true) {
                break;
            }
            if ((*current).matched == true && (*next).matched == false) {
                return;
            }
            continue;
        }
        if (next->first == end) {
            return;
        }

        offset = std::distance(first, current->first);
        next_offset = std::distance(first, next->first);
        if (next_offset > offset) {
            return;
        }
        if (next_offset < offset) {
            break;
        }

        const Cursor current_last = current->last;
        length = std::distance(current->first, current_last);
        const Cursor next_last = next->last;
        next_length = std::distance(next->first, next_last);
        if (length != next_length || (current->matched == false && next->matched == true)) {
            break;
        }
        if ((*current).matched == true && (*next).matched == false) {
            return;
        }
    }

    if (i == Size()) {
        return;
    }
    if (next_offset < offset) {
        Restore(other);
        return;
    }
    if (next_length > length || (current->matched == false && next->matched == true)) {
        Restore(other);
    }
}

}
