#include "input/connection_steps.h"

namespace pattern {

bool Matcher::StepCondition() {
    int index = static_cast<const GroupStep*>(state)->index;
    if (index == 9999) {
        return false;
    }
    if (index > 0) {
        if (index >= 10000) {
            index = expression.Data()->Resolve(index);
        }
        bool success = active->At(index).matched;
        state = state->next;
        return success;
    }
    int id = -1 - index;
    if (id >= 10000) {
        id = expression.Data()->Resolve(id);
    }
    bool success = saved_count && (saved[saved_count - 1].id == id || !index);
    state = state->next;
    return success;
}

}
