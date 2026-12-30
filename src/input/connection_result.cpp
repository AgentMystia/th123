#include "input/connection_matcher.h"

namespace pattern {

void Matches::Start(Cursor position) {
    captures[1].last = position;
    captures[1].matched = captures[1].first != position;
    captures[2].first = position;
    for (size_t i = 3; i < captures.size(); ++i) {
        captures[i].first = captures[i].last = captures[0].last;
        captures[i].matched = false;
    }
}

void __fastcall Matches::Start(unsigned index, Cursor position, bool restore) {
    if (!index && !restore) {
        Start(position);
        return;
    }
    captures[index + 2].first = position;
    if (restore) {
        captures[1].last = position;
        captures[1].matched = captures[1].first != captures[1].last;
    }
}

void Matches::Finish(Cursor position) {
    captures[2].last = position;
    captures[2].matched = true;
    captures[0].first = position;
    captures[0].matched = captures[0].first != captures[0].last;
    unmatched = Capture(position);
}

void __fastcall Matches::End(unsigned index, Cursor position, bool matched, bool restore) {
    if (index) {
        last_closed = index;
    }
    index += 2;
    captures[index].last = position;
    captures[index].matched = matched;
    if (index == 2 && !restore) {
        captures[0].first = position;
        captures[0].matched = captures[0].first != captures[0].last;
        unmatched = Capture(position);
    }
}

}
