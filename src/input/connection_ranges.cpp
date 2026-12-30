#include "input/connection_matcher.h"

#include <algorithm>

namespace pattern {

void __fastcall Matches::Reset(unsigned count, Cursor first, Cursor last) {
    // Slot zero holds the suffix and slot one the prefix.
    Capture empty(last);
    const size_t previous = captures.size();
    if (previous > count + 2) {
        captures.erase(captures.begin() + count + 2, captures.end());
        std::fill(captures.begin(), captures.end(), empty);
    } else {
        std::fill(captures.begin(), captures.end(), empty);
        if (count + 2 != previous) {
            captures.insert(captures.end(), count + 2 - previous, empty);
        }
    }
    captures[1].first = first;
    last_closed = 0;
}

}
