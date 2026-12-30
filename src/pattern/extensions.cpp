#include "pattern/compiler.h"

namespace pattern {

static __forceinline void BeginAssertion(Compiler& compiler, unsigned& offset, bool lookbehind) {
    ++compiler.current;
    Jump* jump = static_cast<Jump*>(compiler.Append(kJump, sizeof(Jump)));
    offset = reinterpret_cast<char*>(jump) - compiler.program->states.data;
    if (lookbehind) {
        // The writer reserves a full group record for the width placeholder.
        compiler.Append(kBackstep, sizeof(BackReference));
    }
    compiler.program->states.Align();
    compiler.branch = compiler.program->states.Size();
}

static __forceinline bool CloseCondition(Compiler& compiler) {
    if (compiler.SyntaxOf(*compiler.current) != kCloseGroup) {
        compiler.Fail(13, compiler.current - compiler.first);
        return false;
    }
    if (++compiler.current == compiler.last) {
        compiler.Fail(13, compiler.current - compiler.first);
        return false;
    }
    return true;
}

bool Compiler::ParseExtension() {
    ++current;
    if (current == last) {
        Fail(13, current - first);
        return false;
    }
    if (SyntaxOf(*current) == kComment) {
        while (current != last && SyntaxOf(*current++) != kCloseGroup) {}
        return true;
    }

    // Append may move the buffer. Only byte offsets survive a nested group.
    unsigned jump_offset = 0;
    int index;
    BackReference* open = static_cast<BackReference*>(Append(kStart, sizeof(BackReference)));
    open->ignore_case = (program->flags & 0x100000) != 0;
    unsigned offset = reinterpret_cast<char*>(open) - program->states.data;
    bool scoped = true;
    unsigned parent_branch = branch;
    program->states.Align();
    unsigned start = branch = program->states.Size();
    unsigned flags = program->flags;
    bool parent_case = restore_case;
    restore_case = false;
    int parent_base = capture_base;
    capture_base = -1;
    char delimiter = *current;
    char stop;
    int target;
    switch (SyntaxOf(delimiter)) {
    case kPipe:
        capture_base = captures;
        // Fall through.
    case kColon:
        open->index = index = 0;
        ++current;
        break;
    case kDigit:
        target = traits->Read(current, last, 10);
        if (target < 0 || SyntaxOf(*current) != kCloseGroup) {
            Fail(6, current - first);
            return false;
        }
        goto recurse;
    case kPlus:
        ++current;
        target = traits->Read(current, last, 10);
        if (target <= 0 || SyntaxOf(*current) != kCloseGroup) {
            Fail(6, current - first);
            return false;
        }
        target += captures;
        goto recurse;
    case kMinus:
        ++current;
        target = traits->Read(current, last, 10);
        if (target <= 0) {
            --current;
            goto options;
        }
        target = captures - target + 1;
        if (target <= 0) {
            Fail(6, current - first);
            return false;
        }
        goto recurse;
    // Negative group indices encode assertions and independent groups.
    case kEquals:
        index = -1;
        open->index = index;
        BeginAssertion(*this, jump_offset, false);
        break;
    case kBang:
        index = -2;
        open->index = index;
        BeginAssertion(*this, jump_offset, false);
        break;
    case kOpenAngle:
        if (++current == last) {
            Fail(13, current - first);
            return false;
        }
        if (SyntaxOf(*current) == kBang) {
            target = -2;
        } else if (SyntaxOf(*current) == kEquals) {
            target = -1;
        } else {
            stop = '>';
            --current;
            goto named;
        }
        open->index = index = target;
        BeginAssertion(*this, jump_offset, true);
        break;
    case kCloseAngle:
        index = -3;
        open->index = index;
        BeginAssertion(*this, jump_offset, false);
        break;
    // A condition can name a group, test recursion or contain an assertion.
    case kOpenGroup: {
        open->index = index = -4;
        if (++current == last) {
            Fail(13, current - first);
            return false;
        }
        int number = traits->Read(current, last, 10);
        if (*current == 'R') {
            if (++current == last) {
                Fail(13, current - first);
                return false;
            }
            if (*current == '&') {
                const char* name = ++current;
                while (current != last && SyntaxOf(*current) != kCloseGroup) {
                    ++current;
                }
                if (current == last) {
                    Fail(13, current - first);
                    return false;
                }
                number = -static_cast<int>(GroupKey(name, current));
            } else {
                number = -traits->Read(current, last, 10);
            }
            BackReference* condition = static_cast<BackReference*>(
                Append(kCondition, sizeof(BackReference)));
            condition->index = number < 0 ? number - 1 : 0;
            if (!CloseCondition(*this)) {
                return false;
            }
            break;
        } else if (*current == '\'' || *current == '<') {
            const char* name = ++current;
            while (current != last && *current != '>' && *current != '\'') {
                ++current;
            }
            if (current == last) {
                Fail(13, current - first);
                return false;
            }
            number = GroupKey(name, current);
            static_cast<BackReference*>(Append(kCondition, sizeof(BackReference)))->index = number;
            if ((*current != '>' && *current != '\'') || ++current == last) {
                Fail(13, current - first);
                return false;
            }
            if (!CloseCondition(*this)) {
                return false;
            }
            break;
        } else if (*current == 'D') {
            const char* keyword = "DEFINE";
            while (*keyword && current != last && *current == *keyword) {
                ++keyword;
                ++current;
            }
            if (current == last || *keyword) {
                Fail(13, current - first);
                return false;
            }
            static_cast<BackReference*>(Append(kCondition, sizeof(BackReference)))->index = 9999;
            if (!CloseCondition(*this)) {
                return false;
            }
            break;
        } else if (number > 0) {
            static_cast<BackReference*>(Append(kCondition, sizeof(BackReference)))->index = number;
            if (!CloseCondition(*this)) {
                return false;
            }
            break;
        } else {
            if (SyntaxOf(*current) != kQuestion) {
                Fail(13, current - first);
                return false;
            }
            if (++current == last) {
                Fail(13, current - first);
                return false;
            }
            // Rewind to the opening parenthesis for the ordinary group reader.
            if (SyntaxOf(*current) == kOpenAngle) {
                if (++current == last ||
                        (SyntaxOf(*current) != kEquals && SyntaxOf(*current) != kBang)) {
                    Fail(13, current - first);
                    return false;
                }
                current -= 3;
            } else {
                if (SyntaxOf(*current) != kEquals && SyntaxOf(*current) != kBang) {
                    Fail(8, current - first);
                    return false;
                }
                current -= 2;
            }
            break;
        }
    }
    case kQuote:
        stop = delimiter;
    named: {
        index = 0;
        if (!(program->flags & 0x400000)) {
            index = ++captures;
            if (program->flags & 0x800000) {
                program->capture_offsets.push_back(CaptureOffsets(current - first - 2, 0));
            }
        }
        open->index = index;
        const char* name = ++current;
        if (current == last) {
            Fail(8, current - first);
            return false;
        }
        while (current != last && *current != stop) {
            ++current;
        }
        if (current == last) {
            Fail(8, current - first);
            return false;
        }
        program->Register(name, current, index);
        ++current;
        break;
    }
    case kCloseGroup:
        Fail(13, current - first);
        return false;
    default:
        if (delimiter == 'R') {
            ++current;
            target = 0;
            if (SyntaxOf(*current) != kCloseGroup) {
                Fail(6, current - first);
                return false;
            }
            goto recurse;
        }
        if (delimiter == '&') {
            const char* name = ++current;
            while (current != last && SyntaxOf(*current) != kCloseGroup) {
                ++current;
            }
            if (current == last) {
                Fail(6, current - first);
                return false;
            }
            target = GroupKey(name, current);
            goto recurse;
        }
        if (delimiter == 'P') {
            if (++current == last) {
                Fail(6, current - first);
                return false;
            }
            if (*current == '>') {
                const char* name = ++current;
                while (current != last && SyntaxOf(*current) != kCloseGroup) {
                    ++current;
                }
                if (current == last) {
                    Fail(6, current - first);
                    return false;
                }
                target = GroupKey(name, current);
                goto recurse;
            }
        }
    options: {
        unsigned next = ParseOptions();
        if (current == last) {
            return false;
        }
        restore_case = (program->flags & 0x100000) != (next & 0x100000);
        open->index = index = 0;
        if (SyntaxOf(*current) == kCloseGroup) {
            SetFlags(next);
            // A bare modifier stays active in the enclosing group.
            parent_case |= restore_case;
            scoped = false;
        } else if (SyntaxOf(*current) == kColon) {
            SetFlags(next);
            ++current;
        } else {
            Fail(13, current - first);
            return false;
        }
        if (restore_case) {
            static_cast<Case*>(Append(kCase, sizeof(Case)))->ignore_case = (next & 0x100000) != 0;
        }
        break;
    }
    recurse:
        open->index = index = 0;
        static_cast<Recursion*>(Append(kRecurse, sizeof(Recursion)))->index = target;
        static_cast<Case*>(Append(kCase, sizeof(Case)))->ignore_case =
            (program->flags & 0x100000) != 0;
        break;
    }

    ParseSequence();
    if (!CloseAlternates(offset)) {
        return false;
    }
    if (current == last) {
        Fail(8, last - first);
        return false;
    }
    ++current;
    if (scoped) {
        if (restore_case) {
            static_cast<Case*>(Append(kCase, sizeof(Case)))->ignore_case = (flags & 0x100000) != 0;
        }
        SetFlags(flags);
    }
    if (jump_offset) {
        program->states.Align();
        Jump* jump = reinterpret_cast<Jump*>(program->states.data + jump_offset);
        jump->target = program->states.Size() - (reinterpret_cast<char*>(jump) - program->states.data);
        if (previous == jump) {
            Fail(17, current - first);
            return false;
        }
    }
    // Conditional groups need exactly one split. With no else clause,
    // the second branch jumps directly to the closing marker.
    if (index == -4) {
        State* split = reinterpret_cast<State*>(program->states.data + start);
        if (split->type != kAlternate) {
            Alternate* alternate = static_cast<Alternate*>(Insert(start, kAlternate, sizeof(Alternate)));
            alternate->target = program->states.data + program->states.Size()
                              - reinterpret_cast<char*>(alternate);
        } else {
            unsigned alternative = static_cast<Alternate*>(split)->target;
            if (reinterpret_cast<State*>(reinterpret_cast<char*>(split) + alternative)->type ==
                    kAlternate) {
                Fail(2, current - first);
                return false;
            }
            split = reinterpret_cast<State*>(reinterpret_cast<char*>(split) + split->next);
            if (split->type == kCondition && static_cast<BackReference*>(split)->index == 9999) {
                Fail(2, current - first);
                return false;
            }
        }
        State* entry = reinterpret_cast<State*>(program->states.data + start);
        entry = reinterpret_cast<State*>(reinterpret_cast<char*>(entry) + entry->next);
        if (entry->type != kCondition && entry->type != kStart) {
            Fail(13, current - first);
            return false;
        }
    }

    BackReference* close = static_cast<BackReference*>(Append(kClose, sizeof(BackReference)));
    close->index = index;
    close->ignore_case = (program->flags & 0x100000) != 0;
    branch = parent_branch;
    group_offset = offset;
    restore_case = parent_case;
    if (max_captures > captures) {
        captures = max_captures;
    }
    capture_base = parent_base;
    if (index > 0) {
        if (program->flags & 0x800000) {
            unsigned end = current - first;
            program->capture_offsets.at(index - 1).second = end - 1;
        }
        if (index < 32) {
            closed_groups |= 1u << (index - 1);
        }
    }
    return true;
}

}
