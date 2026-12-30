#include "pattern/compiler.h"

namespace pattern {

StateType Compiler::ClassifyRepeat(const State* state) const {
    if (state->type == kLoop && state->successor->successor->successor ==
            static_cast<const Loop*>(state)->destination) {
        const State* atom = state->successor;
        switch (atom->type) {
        case kDot:
            return kRepeatDot;
        case kLiteral:
            return kRepeatLiteral;
        case kSet:
            return kRepeatSet;
        case kLongSet:
            if (static_cast<const LongSet*>(atom)->single_character) {
                return kRepeatLongSet;
            }
            break;
        }
    }
    return state->type;
}

}
