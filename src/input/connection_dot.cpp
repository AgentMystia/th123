#include "input/connection_steps.h"

#include <algorithm>
#include <iterator>

namespace pattern {

bool Matcher::RepeatDot() {
    const RepeatStep* loop = static_cast<const RepeatStep*>(state);
    const Step* dot = loop->next;
    unsigned count = 0;
    while (count < loop->minimum) {
        state = dot;
        if (!StepDot()) {
            return false;
        }
        ++count;
    }
    if (loop->greedy && (!(flags & kAnyMatch) || independent)) {
        while (count < loop->maximum) {
            state = dot;
            if (!StepDot()) {
                break;
            }
            ++count;
        }
        if (loop->leading && count < loop->maximum) {
            restart = position;
        }
        if (count - loop->minimum) {
            PushRun(count, loop, position, 7);
        }
        state = loop->target;
        return true;
    }
    if (count < loop->maximum) {
        PushRun(count, loop, position, 8);
    }
    state = loop->target;
    return position == last
        ? (loop->nullable & 2)
        : (loop->map[static_cast<unsigned char>(*position)] & 2) != 0;
}

}
