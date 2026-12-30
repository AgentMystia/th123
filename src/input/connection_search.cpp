#include "input/connection_steps.h"

namespace pattern {

bool Matcher::TryMatch() {
    partial_match = false;
    matched = false;
    state = expression.Data()->first_state;
    active->Start(position);
    restart = position;
    MatchStates();
    if (!matched && partial_match && (flags & kAllowPartial)) {
        matched = true;
        active->End(0, last, false, false);
        position = last;
    }
    if (!matched) {
        position = restart;
    }
    return matched;
}

// The low two bits indicate which alternatives can start on each byte.
bool Matcher::SearchFromStart() {
    const unsigned char* map = expression.Data()->start_map;
    for (;;) {
        while (position != last && !(map[static_cast<unsigned char>(*position)] & 3)) {
            ++position;
        }
        if (position == last) {
            if (expression.Data()->nullable) {
                return TryMatch();
            }
            return false;
        }
        if (TryMatch()) {
            return true;
        }
        if (position == last) {
            return false;
        }
        ++position;
    }
}

bool Traits::IsClass(char ch, unsigned mask) const {
    if ((mask & 0x3ff) && (tables->classes[static_cast<unsigned char>(ch)] & mask & 0x3ff)) {
        return true;
    }
    if ((mask & 0x400) && ch == '_') {
        return true;
    }
    if ((mask & 0x2000) && (ch == '\n' || ch == '\r' || ch == '\f' || ch == '\v')) {
        return true;
    }
    if ((mask & 0x1000) && IsClass(ch, 8) && !IsClass(ch, 0x2000)) {
        return true;
    }
    return false;
}

bool Matcher::SearchWord() {
    const unsigned char* map = expression.Data()->start_map;
    if (!(flags & kPreviousAvailable) && position == first) {
        if (TryMatch()) {
            return true;
        }
    } else {
        --position;
    }
    do {
        while (position != last && traits->IsClass(*position, word_class)) {
            ++position;
        }
        while (position != last && !traits->IsClass(*position, word_class)) {
            ++position;
        }
        if (position == last) {
            return false;
        }
        if ((map[static_cast<unsigned char>(*position)] & 3) && TryMatch()) {
            return true;
        }
    } while (position != last);
    return false;
}

static inline bool IsSeparator(char ch) {
    return ch == '\n' || ch == '\r' || ch == '\f';
}

bool Matcher::SearchLine() {
    const unsigned char* map = expression.Data()->start_map;
    if (TryMatch()) {
        return true;
    }
    do {
        if (position == last) {
            return false;
        }
        while (position != last && !IsSeparator(*position)) {
            ++position;
        }
        if (position == last) {
            return false;
        }
        ++position;
        if (position == last) {
            if (expression.Data()->nullable && TryMatch()) {
                return true;
            }
            return false;
        }
        if ((map[static_cast<unsigned char>(*position)] & 3) && TryMatch()) {
            return true;
        }
    } while (position != last);
    return false;
}

bool Matcher::SearchBuffer() {
    if (position == first && !(flags & kNotBufferStart)) {
        return TryMatch();
    }
    return false;
}

bool Matcher::StepBoundary() {
    bool boundary = position != last
        ? traits->IsClass(*position, word_class) : (flags & kNotWordEnd) != 0;
    if (position == base && !(flags & kPreviousAvailable)) {
        if (flags & kNotWordStart) {
            boundary ^= true;
        }
    } else {
        --position;
        boundary ^= traits->IsClass(*position, word_class);
        ++position;
    }
    if (boundary) {
        state = state->next;
        return true;
    }
    return false;
}

bool Matcher::StepInside() {
    if (position == last) {
        return false;
    }
    bool current = traits->IsClass(*position, word_class);
    if (position == base && !(flags & kPreviousAvailable)) {
        return false;
    }
    --position;
    bool previous = traits->IsClass(*position, word_class);
    ++position;
    if (previous == current) {
        state = state->next;
        return true;
    }
    return false;
}

bool Matcher::StepWordStart() {
    if (position == last) {
        return false;
    }
    if (!traits->IsClass(*position, word_class)) {
        return false;
    }
    if (position == base && !(flags & kPreviousAvailable)) {
        if (flags & kNotWordStart) {
            return false;
        }
    } else {
        Cursor previous = position;
        --previous;
        if (traits->IsClass(*previous, word_class)) {
            return false;
        }
    }
    state = state->next;
    return true;
}

bool Matcher::StepWordEnd() {
    if (position == base && !(flags & kPreviousAvailable)) {
        return false;
    }
    Cursor previous = position;
    --previous;
    if (!traits->IsClass(*previous, word_class)) {
        return false;
    }
    if (position == last) {
        if (flags & kNotWordEnd) {
            return false;
        }
    } else if (traits->IsClass(*position, word_class)) {
        return false;
    }
    state = state->next;
    return true;
}

}
