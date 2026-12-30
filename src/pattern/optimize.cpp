#include "pattern/compiler.h"

namespace pattern {

void Compiler::Optimize(State* state) {
    bool initial = ignore_case;
    typedef std::pair<bool, Alternate*> Branch;
    std::vector<Branch> pending;
    while (state) {
        switch (state->type) {
        case kCase:
            ignore_case = static_cast<Case*>(state)->ignore_case;
            break;
        case kAlternate:
        case kLoop:
        case kRepeatDot:
        case kRepeatLiteral:
        case kRepeatSet:
        case kRepeatLongSet:
            pending.push_back(Branch(ignore_case, static_cast<Alternate*>(state)));
            break;
        case kBackstep: {
            BackstepState* assertion = static_cast<BackstepState*>(state);
            assertion->count = FixedWidth(state->successor);
            if (assertion->count < 0) {
                InvalidProgram(2);
            }
            break;
        }
        }
        state = state->successor;
    }
    while (pending.size()) {
        Branch& branch = pending.back();
        ignore_case = branch.first;
        Alternate* split = branch.second;
        pending.pop_back();
        visited = 0;
        BuildStartMap(split->successor, split->map, &split->nullable, 1);
        visited = 0;
        BuildStartMap(split->destination, split->map, &split->nullable, 2);
        split->type = ClassifyRepeat(split);
    }
    ignore_case = initial;
}

}
