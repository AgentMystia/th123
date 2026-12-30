#include "input/connection_steps.h"

#include <iterator>

namespace pattern {

static inline bool IsSeparator(char ch) {
    return ch == '\n' || ch == '\r' || ch == '\f';
}

bool Matcher::StepLiteral() {
    const TextStep* text = static_cast<const TextStep*>(state);
    unsigned length = text->length;
    unsigned i = 0;
    while (i < length) {
        if (position == last || traits->Translate(*position, ignore_case) != text->Text()[i]) {
            return false;
        }
        ++i;
        ++position;
    }
    state = state->next;
    return true;
}

bool Matcher::StepLineStart() {
    if (position == base) {
        if (!(flags & kPreviousAvailable)) {
            if (!(flags & kNotLineStart)) {
                state = state->next;
                return true;
            }
            return false;
        }
    } else if (flags & kSingleLine) {
        return false;
    }
    Cursor previous = position;
    --previous;
    if (position != last) {
        if (IsSeparator(*previous) && !(*previous == '\r' && *position == '\n')) {
            state = state->next;
            return true;
        }
    } else if (IsSeparator(*previous)) {
        state = state->next;
        return true;
    }
    return false;
}

bool Matcher::StepLineEnd() {
    if (position != last) {
        if (!(flags & kSingleLine) && IsSeparator(*position)) {
            if (position != base || (flags & kPreviousAvailable)) {
                Cursor previous = position;
                --previous;
                if (*previous == '\r' && *position == '\n') {
                    return false;
                }
            }
            state = state->next;
            return true;
        }
    } else if (!(flags & kNotLineEnd)) {
        state = state->next;
        return true;
    }
    return false;
}

bool Matcher::StepDot() {
    if (position == last) {
        return false;
    }
    if (IsSeparator(*position) && !(static_cast<const DotStep*>(state)->mask & dot_mask)) {
        return false;
    }
    if (!*position && (flags & kNoNullDot)) {
        return false;
    }
    state = state->next;
    ++position;
    return true;
}

bool Matcher::StepBegin() {
    if (position == base && !(flags & kNotBufferStart)) {
        state = state->next;
        return true;
    }
    return false;
}

bool Matcher::StepEnd() {
    if (position == last && !(flags & kNotBufferEnd)) {
        state = state->next;
        return true;
    }
    return false;
}

bool Matcher::StepSet() {
    if (position != last) {
        unsigned char key = traits->Translate(*position, ignore_case);
        if (static_cast<const SetStep*>(state)->members[key]) {
            state = state->next;
            ++position;
            return true;
        }
    }
    return false;
}

bool Matcher::StepJump() {
    state = static_cast<const BranchStep*>(state)->target;
    return true;
}

bool Matcher::StepSoftEnd() {
    if (flags & kNotBufferEnd) {
        return false;
    }
    Cursor scan = position;
    while (scan != last && IsSeparator(traits->Translate(*scan, ignore_case))) {
        ++scan;
    }
    if (scan != last) {
        return false;
    }
    state = state->next;
    return true;
}

bool Matcher::StepRestart() {
    if (position == prefix) {
        state = state->next;
        return true;
    }
    return false;
}

bool Matcher::StepBackstep() {
    int available = std::distance(base, position);
    int count = static_cast<const Backstep*>(state)->count;
    if (available < count) {
        return false;
    }
    std::advance(position, -count);
    state = state->next;
    return true;
}

bool Matcher::StepCase() {
    ignore_case = static_cast<const CaseStep*>(state)->ignore_case;
    state = state->next;
    return true;
}

}
