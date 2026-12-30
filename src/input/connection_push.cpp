#include "input/connection_unwind.h"

#include <new>

namespace pattern {

void Matcher::PushCapture(unsigned index, const Capture& value) {
    SavedCapture* saved = Reserve<SavedCapture>();
    new (saved) SavedCapture(index, value);
    stack_top = reinterpret_cast<unsigned*>(saved);
}

void Matcher::PushAssertion(const Step* next, bool positive) {
    SavedAssertion* saved = Reserve<SavedAssertion>();
    new (saved) SavedAssertion(next, position, positive);
    stack_top = reinterpret_cast<unsigned*>(saved);
}

void Matcher::PushAlternative(const Step* next) {
    SavedPosition* saved = Reserve<SavedPosition>();
    new (saved) SavedPosition(4, next, position);
    stack_top = reinterpret_cast<unsigned*>(saved);
}

// Re-entering an outer loop restores the count and cursor from the
// earlier record. A new nested loop starts with zero iterations.
Repeat::Repeat(int id, Repeat*& top, Cursor position) : position(position) {
    this->id = id;
    head = &top;
    previous = top;
    top = this;
    Repeat* current = previous;
    if (previous->id < this->id) {
        count = 0;
    } else {
        while (current->id != this->id) {
            current = current->previous;
        }
        count = current->count;
        this->position = current->position;
    }
}

void Matcher::PushRepeat(int id, Repeat*& top) {
    SavedRepeat* saved = Reserve<SavedRepeat>();
    new (saved) SavedRepeat(id, top, position);
    stack_top = reinterpret_cast<unsigned*>(saved);
}

void Matcher::PushRun(unsigned count, const RepeatStep* repeat, Cursor position, unsigned type) {
    SavedRun* saved = Reserve<SavedRun>();
    new (saved) SavedRun(type, count, repeat, position);
    stack_top = reinterpret_cast<unsigned*>(saved);
}

void Matcher::PushLazy(const Step* next) {
    SavedPosition* saved = Reserve<SavedPosition>();
    new (saved) SavedPosition(13, next, position);
    stack_top = reinterpret_cast<unsigned*>(saved);
}

void Matcher::PushReturn(int id, const Step* next, const Matches& matches) {
    SavedReturn* saved = reinterpret_cast<SavedReturn*>(stack_top) - 1;
    if (reinterpret_cast<unsigned*>(saved) < reinterpret_cast<unsigned*>(stack)) {
        ExtendStack();
        saved = reinterpret_cast<SavedReturn*>(stack_top) - 1;
    }
    new (saved) SavedReturn(id, next, matches);
    stack_top = reinterpret_cast<unsigned*>(saved);
}

}
