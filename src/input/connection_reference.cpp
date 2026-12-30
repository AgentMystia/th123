#include "input/connection_steps.h"

template __declspec(noinline) const pattern::Capture&
    std::vector<pattern::Capture>::operator[](size_t) const;

namespace pattern {

bool Matcher::StepBackRef() {
    Cursor current = active->At(static_cast<const GroupStep*>(state)->index).first;
    Cursor end = active->At(static_cast<const GroupStep*>(state)->index).last;
    while (current != end) {
        if (position == last ||
            traits->Translate(*position, ignore_case) != traits->Translate(*current, ignore_case)) {
            return false;
        }
        ++current;
        ++position;
    }
    state = state->next;
    return true;
}

}
