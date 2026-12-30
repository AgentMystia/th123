#include "input/connection_unwind.h"
#include "pattern/error.h"

#include <new>

namespace pattern {

void __fastcall RaiseRuntime(const std::runtime_error& error) {
    ThrowRuntime(error);
}

void Matcher::ExtendStack() {
    if (blocks_left) {
        --blocks_left;
        StackBlock* next = TakeBlock();
        SavedBlock* saved = reinterpret_cast<SavedBlock*>(next + 1) - 1;
        new (saved) SavedBlock(stack, stack_top);
        stack = next;
        stack_top = reinterpret_cast<unsigned*>(saved);
    } else {
        MatchError(*traits, 15);
    }
}

bool Matcher::UnwindRestore(bool matched) {
    SavedReturn* frame = reinterpret_cast<SavedReturn*>(stack_top);
    if (!matched) {
        saved[saved_count].id = frame->id;
        saved[saved_count].continuation = frame->continuation;
        saved[saved_count].matches.Restore(frame->matches);
        ++saved_count;
    }
    frame->~SavedReturn();
    stack_top = reinterpret_cast<unsigned*>(frame + 1);
    return true;
}

}
