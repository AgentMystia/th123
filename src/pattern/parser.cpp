#include "pattern/compiler.h"

namespace pattern {

bool Compiler::ParseLiteral() {
    if ((program->flags & 0xa03) != 0x800 || !traits->IsClass(*current, space_mask)) {
        AppendLiteral(*current);
    }
    ++current;
    return true;
}

bool Compiler::CloseAlternates(long offset) {
    if (branch == program->states.Size() && jumps.size() && jumps.back() > offset &&
            ((program->flags & 3) || (program->flags & 0x1000000))) {
        Fail(17, current - first);
        return false;
    }
    while (jumps.size() && jumps.back() > offset) {
        long pos = jumps.back();
        jumps.pop_back();
        program->states.Align();
        Jump* jump = reinterpret_cast<Jump*>(program->states.data + pos);
        jump->target = program->states.Size() - pos;
    }
    return true;
}

void Compiler::Parse(const char* start, const char* end, unsigned flags) {
    program->flags = flags;
    bool icase = ignore_case = (flags & 0x100000) != 0;
    current = first = start;
    last = end;
    if (start == end && ((flags & 3) || (flags & 0x1000000))) {
        Fail(17, 0);
        return;
    }
    switch (flags & 3) {
    case 0: {
        read_one = &Compiler::ParsePerl;
        BackReference* state = static_cast<BackReference*>(Append(kStart, sizeof(BackReference)));
        state->index = 0;
        state->ignore_case = (program->flags & 0x100000) != 0;
        break;
    }
    case 1:
        read_one = &Compiler::ParseBasic;
        break;
    case 2:
        read_one = &Compiler::ParseLiteral;
        break;
    }
    bool ok = true;
    while (current != last && (ok = (this->*read_one)())) {}
    CloseAlternates(-1);
    program->flags = flags;
    if (ignore_case != icase) {
        ignore_case = icase;
    }
    if (!ok) {
        Fail(8, current - first);
        return;
    }
    if (!program->status) {
        program->capture_count = captures + 1;
        Finalize(start, end);
    }
}

}
