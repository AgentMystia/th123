#include "input/connection_steps.h"

template __declspec(noinline) pattern::Cursor& pattern::Cursor::operator++();

namespace pattern {

// The narrow character specialization has no combining marks.
static inline bool IsCombining(char) {
    return false;
}

bool Matcher::StepGrapheme() {
    if (position == last) {
        return false;
    }
    if (IsCombining(*position)) {
        return false;
    }
    do {
        ++position;
    } while (position != last && IsCombining(*position));
    state = state->next;
    return true;
}

}
