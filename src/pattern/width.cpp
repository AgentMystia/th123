#include "pattern/compiler.h"

namespace pattern {

int Compiler::FixedWidth(State* state) {
    int width = 0;
    while (state) {
        switch (state->type) {
        case kStart: {
            int index = static_cast<BackReference*>(state)->index;
            if (index == -1 || index == -2) {
                state = static_cast<Jump*>(state->successor)->destination->successor;
                continue;
            }
            if (index == -3) {
                state = state->successor->successor;
                continue;
            }
            break;
        }
        case kClose: {
            int index = static_cast<BackReference*>(state)->index;
            if (index == -1 || index == -2) {
                return width;
            }
            break;
        }
        case kLiteral:
            width += static_cast<Literal*>(state)->length;
            break;
        case kLoop:
        case kRepeatDot:
        case kRepeatLiteral:
        case kRepeatSet:
        case kRepeatLongSet:
        case kBackReference:
        case kBackstep:
        case kGrapheme: {
            state->type = ClassifyRepeat(state);
            if (state->type != kRepeatDot && state->type != kRepeatLiteral &&
                    state->type != kRepeatSet &&
                    (state->type != kRepeatLongSet ||
                     !static_cast<LongSet*>(state->successor)->single_character)) {
                return -1;
            }
            Loop* loop = static_cast<Loop*>(state);
            if (loop->maximum != loop->minimum) {
                return -1;
            }
            width += loop->minimum;
            state = loop->destination;
            continue;
        }
        case kJump:
            state = static_cast<Jump*>(state)->destination;
            continue;
        case kLongSet:
            if (!static_cast<LongSet*>(state)->single_character) {
                return -1;
            }
            // Fall through.
        case kDot:
        case kSet:
            ++width;
            break;
        }
        state = state->successor;
    }
    return -1;
}

}
