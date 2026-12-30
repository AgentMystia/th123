#include "input/connection_steps.h"

#include <algorithm>
#include <iterator>

namespace pattern {

bool Matcher::RepeatAny() {
    if (flags & kNoNullDot) {
        return RepeatDot();
    }
    const RepeatStep* loop = static_cast<const RepeatStep*>(state);
    if (!(dot_mask & static_cast<const DotStep*>(loop->next)->mask)) {
        return RepeatDot();
    }
    bool greedy = loop->greedy && (!(flags & kAnyMatch) || independent);
    unsigned count = (std::min)(static_cast<unsigned>(std::distance(position, last)),
                                greedy ? loop->maximum : loop->minimum);
    if (loop->minimum > count) {
        position = last;
        return false;
    }
    position += count;
    if (greedy) {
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
        PushRun(count, loop, position, 9);
    }
    state = loop->target;
    return position == last
        ? (loop->nullable & 2)
        : (loop->map[static_cast<unsigned char>(*position)] & 2) != 0;
}

bool Matcher::StepRepeatLiteral() {
    const RepeatStep* loop = static_cast<const RepeatStep*>(state);
    char value = static_cast<const TextStep*>(loop->next)->Text()[0];
    bool greedy = loop->greedy && (!(flags & kAnyMatch) || independent);
    unsigned limit = greedy ? loop->maximum : loop->minimum;
    Cursor end = position;
    end += (std::min)(static_cast<unsigned>(std::distance(position, last)), limit);
    Cursor start = position;
    while (position != end &&
           traits->Translate(*position, ignore_case) == value) {
        ++position;
    }
    unsigned count = std::distance(start, position);
    if (count < loop->minimum) {
        return false;
    }
    if (greedy) {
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
        PushRun(count, loop, position, 10);
    }
    state = loop->target;
    return position == last
        ? (loop->nullable & 2)
        : (loop->map[static_cast<unsigned char>(*position)] & 2) != 0;
}

bool Matcher::StepRepeatSet() {
    const RepeatStep* loop = static_cast<const RepeatStep*>(state);
    const unsigned char* members = static_cast<const SetStep*>(loop->next)->members;
    bool greedy = loop->greedy && (!(flags & kAnyMatch) || independent);
    unsigned limit = greedy ? loop->maximum : loop->minimum;
    Cursor end = position;
    end += (std::min)(static_cast<unsigned>(std::distance(position, last)), limit);
    Cursor start = position;
    while (position != end &&
           members[static_cast<unsigned char>(traits->Translate(*position, ignore_case))]) {
        ++position;
    }
    unsigned count = std::distance(start, position);
    if (count < loop->minimum) {
        return false;
    }
    if (greedy) {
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
        PushRun(count, loop, position, 11);
    }
    state = loop->target;
    return position == last
        ? (loop->nullable & 2)
        : (loop->map[static_cast<unsigned char>(*position)] & 2) != 0;
}

bool Matcher::StepRepeatLongSet() {
    const RepeatStep* loop = static_cast<const RepeatStep*>(state);
    const LongSet* set = reinterpret_cast<const LongSet*>(loop->next);
    bool greedy = loop->greedy && (!(flags & kAnyMatch) || independent);
    unsigned limit = greedy ? loop->maximum : loop->minimum;
    Cursor end = position;
    end += (std::min)(static_cast<unsigned>(std::distance(position, last)), limit);
    Cursor start = position;
    while (position != end &&
           position != TestLongSet(position, last, set, expression.Data(), ignore_case)) {
        ++position;
    }
    unsigned count = std::distance(start, position);
    if (count < loop->minimum) {
        return false;
    }
    if (greedy) {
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
        PushRun(count, loop, position, 12);
    }
    state = loop->target;
    return position == last
        ? (loop->nullable & 2)
        : (loop->map[static_cast<unsigned char>(*position)] & 2) != 0;
}

}
