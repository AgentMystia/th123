#include "pattern/compiler.h"

namespace pattern {

unsigned Compiler::Restart(const State* state) const {
    while (state) {
        switch (state->type) {
        case kStart:
        case kClose:
            state = state->successor;
            break;
        case kLineStart:
            return 2;
        case kWordStart:
            return 1;
        case kBufferStart:
            return 3;
        case kRestart:
            return 4;
        default:
            return 0;
        }
    }
    return 0;
}

void Compiler::MarkLeading(State* state) {
    do {
        switch (state->type) {
        case kStart: {
            int index = static_cast<BackReference*>(state)->index;
            if (index < 0) {
                if (index == -1 || index == -2) {
                    Jump* branch = static_cast<Jump*>(state->successor);
                    state = branch->destination;
                } else if (index == -3) {
                    state = state->successor->successor;
                    continue;
                } else {
                    return;
                }
            }
            break;
        }
        case kClose:
        case kLineStart:
        case kLineEnd:
        case kBoundary:
        case kInsideWord:
        case kWordStart:
        case kWordEnd:
        case kBufferStart:
        case kBufferEnd:
        case kRestart:
            state = state->successor;
            continue;
        case kRepeatDot:
        case kRepeatLiteral:
        case kRepeatSet:
        case kRepeatLongSet:
            if (!has_back_reference) {
                static_cast<Loop*>(state)->leading = true;
            }
            return;
        default:
            return;
        }
        state = state->successor;
    } while (state);
}

}
