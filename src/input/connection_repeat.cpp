#include "input/connection_steps.h"
#include "input/connection_unwind.h"

namespace pattern {

// VC8 changes the iterator lifetimes and the saved registers if the
// tails of these specializations are extracted, even with __forceinline.
// The nullable tests compare with zero on the left to keep the original
// full-width flag checks.

bool Matcher::UnwindGreedy(bool matched) {
    SavedRun* run = reinterpret_cast<SavedRun*>(stack_top);
    if (matched) {
        stack_top = reinterpret_cast<unsigned*>(run + 1);
        return true;
    }
    const RepeatStep* loop = run->repeat;
    unsigned available = run->count - loop->minimum;
    if ((flags & kAllowPartial) && position == last) {
        partial_match = true;
    }
    position = run->position;
    do {
        --position;
        --available;
        ++steps;
    } while (available && !(loop->map[static_cast<unsigned char>(*position)] & 2));
    if (!available) {
        stack_top += sizeof(SavedRun) / sizeof(unsigned);
        if (!(loop->map[static_cast<unsigned char>(*position)] & 2)) {
            return true;
        }
    } else {
        run->count = loop->minimum + available;
        run->position = position;
    }
    state = loop->target;
    return false;
}

bool Matcher::UnwindDot(bool matched) {
    SavedRun* run = reinterpret_cast<SavedRun*>(stack_top);
    if (matched) {
        stack_top = reinterpret_cast<unsigned*>(run + 1);
        return true;
    }
    unsigned count = run->count;
    const RepeatStep* loop = run->repeat;
    state = loop->next;
    position = run->position;
    if (position != last) {
        do {
            if (!StepDot()) {
                stack_top += sizeof(SavedRun) / sizeof(unsigned);
                return true;
            }
            ++count;
            ++steps;
            state = loop->next;
        } while (count < loop->maximum && position != last &&
                 !(loop->map[static_cast<unsigned char>(*position)] & 2));
    }
    if (position == last) {
        stack_top += sizeof(SavedRun) / sizeof(unsigned);
        if ((flags & kAllowPartial) && position == last && position != prefix) {
            partial_match = true;
        }
        if (0 == (loop->nullable & 2)) {
            return true;
        }
    } else if (count == loop->maximum) {
        stack_top += sizeof(SavedRun) / sizeof(unsigned);
        if (!(loop->map[static_cast<unsigned char>(*position)] & 2)) {
            return true;
        }
    } else {
        run->count = count;
        run->position = position;
    }
    state = loop->target;
    return false;
}

bool Matcher::UnwindAny(bool matched) {
    SavedRun* run = reinterpret_cast<SavedRun*>(stack_top);
    if (matched) {
        stack_top = reinterpret_cast<unsigned*>(run + 1);
        return true;
    }
    unsigned count = run->count;
    const RepeatStep* loop = run->repeat;
    position = run->position;
    if (position != last) {
        do {
            ++position;
            ++count;
            ++steps;
        } while (count < loop->maximum && position != last &&
                 !(loop->map[static_cast<unsigned char>(*position)] & 2));
    }
    if (position == last) {
        stack_top += sizeof(SavedRun) / sizeof(unsigned);
        if ((flags & kAllowPartial) && position == last && position != prefix) {
            partial_match = true;
        }
        if (0 == (loop->nullable & 2)) {
            return true;
        }
    } else if (count == loop->maximum) {
        stack_top += sizeof(SavedRun) / sizeof(unsigned);
        if (!(loop->map[static_cast<unsigned char>(*position)] & 2)) {
            return true;
        }
    } else {
        run->count = count;
        run->position = position;
    }
    state = loop->target;
    return false;
}

bool Matcher::UnwindLiteral(bool matched) {
    SavedRun* run = reinterpret_cast<SavedRun*>(stack_top);
    if (matched) {
        stack_top = reinterpret_cast<unsigned*>(run + 1);
        return true;
    }
    unsigned count = run->count;
    const RepeatStep* loop = run->repeat;
    state = loop->next;
    char ch = static_cast<const TextStep*>(state)->Text()[0];
    position = run->position;
    if (position != last) {
        do {
            if (traits->Translate(*position, ignore_case) != ch) {
                stack_top += sizeof(SavedRun) / sizeof(unsigned);
                return true;
            }
            ++count;
            ++position;
            ++steps;
            state = loop->next;
        } while (count < loop->maximum && position != last &&
                 !(loop->map[static_cast<unsigned char>(*position)] & 2));
    }
    if (loop->leading && count < loop->maximum) {
        restart = position;
    }
    if (position == last) {
        stack_top += sizeof(SavedRun) / sizeof(unsigned);
        if ((flags & kAllowPartial) && position == last && position != prefix) {
            partial_match = true;
        }
        if (0 == (loop->nullable & 2)) {
            return true;
        }
    } else if (count == loop->maximum) {
        stack_top += sizeof(SavedRun) / sizeof(unsigned);
        if (!(loop->map[static_cast<unsigned char>(*position)] & 2)) {
            return true;
        }
    } else {
        run->count = count;
        run->position = position;
    }
    state = loop->target;
    return false;
}

bool Matcher::UnwindSet(bool matched) {
    SavedRun* run = reinterpret_cast<SavedRun*>(stack_top);
    if (matched) {
        stack_top = reinterpret_cast<unsigned*>(run + 1);
        return true;
    }
    unsigned count = run->count;
    const RepeatStep* loop = run->repeat;
    state = loop->next;
    const unsigned char* members = static_cast<const SetStep*>(loop->next)->members;
    position = run->position;
    if (position != last) {
        do {
            if (!members[static_cast<unsigned char>(traits->Translate(*position, ignore_case))]) {
                stack_top += sizeof(SavedRun) / sizeof(unsigned);
                return true;
            }
            ++count;
            ++position;
            ++steps;
            state = loop->next;
        } while (count < loop->maximum && position != last &&
                 !(loop->map[static_cast<unsigned char>(*position)] & 2));
    }
    if (loop->leading && count < loop->maximum) {
        restart = position;
    }
    if (position == last) {
        stack_top += sizeof(SavedRun) / sizeof(unsigned);
        if ((flags & kAllowPartial) && position == last && position != prefix) {
            partial_match = true;
        }
        if (0 == (loop->nullable & 2)) {
            return true;
        }
    } else if (count == loop->maximum) {
        stack_top += sizeof(SavedRun) / sizeof(unsigned);
        if (!(loop->map[static_cast<unsigned char>(*position)] & 2)) {
            return true;
        }
    } else {
        run->count = count;
        run->position = position;
    }
    state = loop->target;
    return false;
}

bool Matcher::UnwindLongSet(bool matched) {
    SavedRun* run = reinterpret_cast<SavedRun*>(stack_top);
    if (matched) {
        stack_top = reinterpret_cast<unsigned*>(run + 1);
        return true;
    }
    const RepeatStep* loop = run->repeat;
    unsigned count = run->count;
    state = loop->next;
    const LongSet* set = reinterpret_cast<const LongSet*>(state);
    position = run->position;
    if (position != last) {
        do {
            if (position == TestLongSet(position, last, set, expression.Data(), ignore_case)) {
                stack_top += sizeof(SavedRun) / sizeof(unsigned);
                return true;
            }
            ++position;
            ++count;
            ++steps;
            state = loop->next;
        } while (count < loop->maximum && position != last &&
                 !(loop->map[static_cast<unsigned char>(*position)] & 2));
    }
    if (loop->leading && count < loop->maximum) {
        restart = position;
    }
    if (position == last) {
        stack_top += sizeof(SavedRun) / sizeof(unsigned);
        if ((flags & kAllowPartial) && position == last && position != prefix) {
            partial_match = true;
        }
        if (0 == (loop->nullable & 2)) {
            return true;
        }
    } else if (count == loop->maximum) {
        stack_top += sizeof(SavedRun) / sizeof(unsigned);
        if (!(loop->map[static_cast<unsigned char>(*position)] & 2)) {
            return true;
        }
    } else {
        run->count = count;
        run->position = position;
    }
    state = loop->target;
    return false;
}

bool Matcher::StepLongSet() {
    if (position == last) {
        return false;
    }
    Cursor next;
    {
        const LongSet* set = reinterpret_cast<const LongSet*>(state);
        const Cursor found = TestLongSet(position, last, set, expression.Data(), ignore_case);
        next = found;
    }
    if (next != position) {
        state = state->next;
        position = next;
        return true;
    }
    return false;
}

}
