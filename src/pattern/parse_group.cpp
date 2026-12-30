#include "pattern/compiler.h"

namespace pattern {

bool Compiler::ParseGroup() {
    ++current;
    if (current == last) {
        Fail(8, current - first);
        return false;
    }
    if ((!(program->flags & 0x203) || (program->flags & 0x1003) == 0x1001) &&
            SyntaxOf(*current) == kQuestion) {
        return ParseExtension();
    }

    unsigned index = 0;
    if (!(program->flags & 0x400000)) {
        index = ++captures;
        if (program->flags & 0x800000) {
            program->capture_offsets.push_back(CaptureOffsets(current - first - 1, 0));
        }
    }
    BackReference* open = static_cast<BackReference*>(Append(kStart, sizeof(BackReference)));
    open->index = index;
    open->ignore_case = (program->flags & 0x100000) != 0;
    unsigned offset = reinterpret_cast<char*>(open) - program->states.data;

    unsigned parent_branch = branch;
    program->states.Align();
    branch = program->states.Size();
    unsigned flags = program->flags;
    bool parent_case = restore_case;
    restore_case = false;
    int parent_base = capture_base;
    capture_base = -1;
    ParseSequence();
    if (!CloseAlternates(offset)) {
        return false;
    }
    if (restore_case) {
        static_cast<Case*>(Append(kCase, sizeof(Case)))->ignore_case = (flags & 0x100000) != 0;
    }
    SetFlags(flags);
    restore_case = parent_case;
    capture_base = parent_base;
    if (current == last) {
        Fail(8, last - first);
        return false;
    }
    if (index && (program->flags & 0x800000)) {
        program->capture_offsets.at(index - 1).second = current - first;
    }
    ++current;
    BackReference* close = static_cast<BackReference*>(Append(kClose, sizeof(BackReference)));
    close->index = index;
    close->ignore_case = (program->flags & 0x100000) != 0;
    group_offset = offset;
    branch = parent_branch;
    if (index - 1 <= 30) {
        closed_groups |= 1u << (index - 1);
    }
    return true;
}

}
