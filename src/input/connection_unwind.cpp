#include "input/connection_unwind.h"

namespace pattern {

const Matcher::UnwindMethod unwind_methods[16] = {
    &Matcher::UnwindEnd,
    &Matcher::UnwindCapture,
    &Matcher::UnwindStop,
    &Matcher::UnwindAssertion,
    &Matcher::UnwindAlternative,
    &Matcher::UnwindRepeat,
    &Matcher::UnwindBlock,
    &Matcher::UnwindGreedy,
    &Matcher::UnwindDot,
    &Matcher::UnwindAny,
    &Matcher::UnwindLiteral,
    &Matcher::UnwindSet,
    &Matcher::UnwindLongSet,
    &Matcher::UnwindLazy,
    &Matcher::UnwindRestore,
    &Matcher::UnwindSave
};

bool Matcher::UnwindEnd(bool) {
    state = NULL;
    return false;
}

bool Matcher::UnwindCapture(bool matched) {
    SavedCapture* saved = reinterpret_cast<SavedCapture*>(stack_top);
    if (!matched) {
        active->Start(saved->index, saved->value.first, !saved->index);
        active->End(saved->index, saved->value.last, saved->value.matched, !saved->index);
    }
    stack_top = reinterpret_cast<unsigned*>(saved + 1);
    return true;
}

bool Matcher::UnwindStop(bool) {
    ++stack_top;
    state = NULL;
    return false;
}

bool Matcher::UnwindAssertion(bool matched) {
    SavedAssertion* saved = reinterpret_cast<SavedAssertion*>(stack_top);
    state = saved->state;
    position = saved->position;
    bool success = matched == saved->positive;
    unwinding = saved->positive ? matched : !matched;
    stack_top = reinterpret_cast<unsigned*>(saved + 1);
    return !success;
}

bool Matcher::UnwindAlternative(bool matched) {
    SavedPosition* saved = reinterpret_cast<SavedPosition*>(stack_top);
    if (!matched) {
        state = saved->state;
        position = saved->position;
    }
    stack_top = reinterpret_cast<unsigned*>(saved + 1);
    return matched;
}

bool Matcher::UnwindRepeat(bool) {
    SavedRepeat* saved = reinterpret_cast<SavedRepeat*>(stack_top);
    saved->~SavedRepeat();
    stack_top = reinterpret_cast<unsigned*>(saved + 1);
    return true;
}

bool Matcher::UnwindBlock(bool) {
    SavedBlock* saved = reinterpret_cast<SavedBlock*>(stack_top);
    StackBlock* block = stack;
    stack = saved->block;
    stack_top = saved->top;
    ReturnBlock(block);
    return true;
}

bool Matcher::UnwindLazy(bool matched) {
    SavedPosition* saved = reinterpret_cast<SavedPosition*>(stack_top);
    if (!matched) {
        position = saved->position;
        state = saved->state;
        ++repeat->count;
    }
    stack_top = reinterpret_cast<unsigned*>(saved + 1);
    return matched;
}

bool Matcher::UnwindSave(bool matched) {
    unsigned* saved = stack_top;
    if (!matched) {
        --saved_count;
    }
    stack_top = saved + 1;
    return true;
}

}
