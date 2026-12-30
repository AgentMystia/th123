#include "input/connection_steps.h"
#include "input/connection_unwind.h"

#include <new>

namespace pattern {

bool Matcher::StepFork() {
    const SplitStep* split = static_cast<const SplitStep*>(state);
    bool take;
    bool skip;
    if (position == last) {
        take = (split->nullable & 1) != 0;
        skip = (split->nullable & 2) != 0;
    } else {
        take = (split->map[static_cast<unsigned char>(*position)] & 1) != 0;
        skip = (split->map[static_cast<unsigned char>(*position)] & 2) != 0;
    }
    if (take) {
        if (skip) {
            PushAlternative(split->target);
        }
        state = state->next;
        return true;
    }
    if (skip) {
        state = split->target;
        return true;
    }
    return false;
}

bool Matcher::StepLoop() {
    const RepeatStep* loop = static_cast<const RepeatStep*>(state);
    bool take;
    bool skip;
    if (position == last) {
        take = (loop->nullable & 1) != 0;
        skip = (loop->nullable & 2) != 0;
    } else {
        take = (loop->map[static_cast<unsigned char>(*position)] & 1) != 0;
        skip = (loop->map[static_cast<unsigned char>(*position)] & 2) != 0;
    }
    if (*stack_top != 5 || reinterpret_cast<SavedRepeat*>(stack_top)->value.id != loop->id ||
        repeat->id != loop->id) {
        PushRepeat(loop->id, repeat);
    }
    repeat->CheckProgress(position, loop->maximum);
    if (repeat->count < loop->minimum) {
        if (take) {
            ++repeat->count;
            state = loop->next;
            return true;
        }
        return false;
    }
    if (loop->greedy && (!(flags & kAnyMatch) || independent)) {
        if (repeat->count < loop->maximum && take) {
            if (skip) {
                PushAlternative(loop->target);
            }
            ++repeat->count;
            state = loop->next;
            return true;
        }
        if (skip) {
            state = loop->target;
            return true;
        }
    } else {
        if (skip) {
            if (repeat->count < loop->maximum && take) {
                PushLazy(loop->next);
            }
            state = loop->target;
            return true;
        }
        if (repeat->count < loop->maximum && take) {
            ++repeat->count;
            state = loop->next;
            return true;
        }
    }
    return false;
}

SavedReturn::SavedReturn(int id, const Step* continuation, const Matches& matches)
    : type(14), id(id), continuation(continuation), matches(matches) {}

bool Matcher::StepRecurse() {
    unsigned* marker = Reserve<unsigned>();
    new (marker) unsigned(15);
    stack_top = marker;
    if (static_cast<unsigned>(saved_count) >= 50) {
        return false;
    }
    saved[saved_count].continuation = state->next;
    saved[saved_count].matches.Restore(*active);
    state = static_cast<const BranchStep*>(state)->target;
    saved[saved_count].id = static_cast<const GroupStep*>(state)->index;
    ++saved_count;
    return true;
}

}
