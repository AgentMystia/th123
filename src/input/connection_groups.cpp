#include "input/connection_steps.h"

namespace pattern {

bool Matcher::StepOpen() {
    const GroupStep* group = static_cast<const GroupStep*>(state);
    int index = group->index;
    ignore_case = group->ignore_case;
    switch (index) {
    case 0:
        state = state->next;
        return true;
    case -1:
    case -2: {
        const BranchStep* jump = static_cast<const BranchStep*>(state->next);
        const Step* next = jump->target->next;
        state = jump->next;
        PushAssertion(next, index == -1);
        return true;
    }
    case -3: {
        bool previous = independent;
        independent = true;
        const BranchStep* jump = static_cast<const BranchStep*>(state->next);
        const Step* next = jump->target->next;
        state = jump->next;
        bool success = MatchStates();
        state = next;
        independent = previous;
        return success;
    }
    case -4: {
        const BranchStep* branch = static_cast<const BranchStep*>(state->next);
        state = branch->next;
        if (state->type == kCondition) {
            if (!StepCondition()) {
                state = branch->target;
            }
        } else {
            bool negate = static_cast<const GroupStep*>(state)->index == -2;
            const BranchStep* jump = static_cast<const BranchStep*>(state->next);
            const Step* next = jump->target->next;
            state = jump->next;
            Cursor saved = position;
            bool success = MatchStates();
            position = saved;
            if (negate) {
                success = !success;
            }
            if (success) {
                state = next;
            } else {
                state = branch->target;
            }
        }
        return true;
    }
    case -5:
        PushCapture(0, active->At(0));
        active->Start(0, position, true);
        state = state->next;
        return true;
    default:
        if (!(flags & kNoGroups)) {
            PushCapture(index, active->At(index));
            active->Start(index, position);
        }
        state = state->next;
        return true;
    }
}

bool Matcher::StepClose() {
    const GroupStep* group = static_cast<const GroupStep*>(state);
    int index = group->index;
    ignore_case = group->ignore_case;
    if (index > 0) {
        if (!(flags & kNoGroups)) {
            active->End(index, position, true, false);
        }
        if (saved_count && index == saved[saved_count - 1].id) {
            --saved_count;
            state = saved[saved_count].continuation;
            active->Restore(saved[saved_count].matches);
            PushReturn(saved[saved_count].id, saved[saved_count].continuation,
                       saved[saved_count].matches);
        }
    } else if (index < 0 && index != -4) {
        state = NULL;
        return true;
    }
    state = state->next;
    return true;
}

bool Matcher::StepAccept() {
    if (saved_count) {
        --saved_count;
        state = saved[saved_count].continuation;
        active->Restore(saved[saved_count].matches);
        PushReturn(saved[saved_count].id, saved[saved_count].continuation,
                   saved[saved_count].matches);
        return true;
    }
    if ((flags & kNotEmpty) && position == active->At(0).first) {
        return false;
    }
    if ((flags & kWholeBuffer) && position != last) {
        return false;
    }
    if ((flags & kNotInitialEmpty) && position == prefix) {
        return false;
    }
    active->Finish(position);
    state = NULL;
    matched = true;
    if (flags & kPosix) {
        output.KeepBest(*active);
        if (!(flags & kAnyMatch)) {
            return false;
        }
    }
    return true;
}

}
