#include "pattern/compiler.h"

#include <string.h>

namespace pattern {

void Compiler::ResolveOffsets(State* state) {
    while (state) {
        switch (state->type) {
        case kRecurse:
            has_recursion = true;
            break;
        case kLoop:
        case kRepeatDot:
        case kRepeatLiteral:
        case kRepeatSet:
        case kRepeatLongSet:
            static_cast<Loop*>(state)->id = loop_count++;
            // Fall through.
        case kAlternate:
            memset(static_cast<Alternate*>(state)->map, 0, 256);
            static_cast<Alternate*>(state)->nullable = 0;
            // Fall through.
        case kJump: {
            Jump* jump = static_cast<Jump*>(state);
            jump->destination = reinterpret_cast<State*>(reinterpret_cast<char*>(jump) + jump->target);
            break;
        }
        }
        if (state->next) {
            state->successor = reinterpret_cast<State*>(reinterpret_cast<char*>(state) + state->next);
        } else {
            state->successor = NULL;
        }
        state = state->successor;
    }
}

}
