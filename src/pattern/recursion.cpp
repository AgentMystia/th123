#include "pattern/compiler.h"

namespace pattern {

void Compiler::ResolveRecursion(State* state) {
    State* first = state;
    for (; state; state = state->successor) {
        switch (state->type) {
        case kCondition: {
            int key = static_cast<BackReference*>(state)->index;
            if (key < 0) {
                key = -1 - key;
                if (key >= 10000) {
                    int resolved = program->Resolve(key);
                    if (resolved <= 0) {
                        InvalidProgram(2);
                    }
                }
            }
            break;
        }
        case kRecurse: {
            Recursion* call = static_cast<Recursion*>(state);
            int index = call->index;
            State* group = first;
            if (index > 10000) {
                index = program->Resolve(index);
            }
            while (group) {
                if (group->type == kStart && static_cast<BackReference*>(group)->index == index) {
                    break;
                }
                group = group->successor;
            }
            if (group) {
                call->start = group;
            } else {
                InvalidProgram(2);
            }
            break;
        }
        }
    }
}

}
