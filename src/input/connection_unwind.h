#pragma once

#include "input/connection_matcher.h"

namespace pattern {

// Each record starts with its index in the unwind method table.
struct SavedCapture {
    unsigned type;
    unsigned index;
    Capture value;

    SavedCapture(unsigned index, const Capture& value) : type(1), index(index), value(value) {}
};

struct SavedPosition {
    unsigned type;
    const Step* state;
    Cursor position;

    SavedPosition(unsigned type, const Step* state, Cursor position)
        : type(type), state(state), position(position) {}
};

struct SavedAssertion : SavedPosition {
    bool positive;

    SavedAssertion(const Step* state, Cursor position, bool positive)
        : SavedPosition(3, state, position), positive(positive) {}
};

struct SavedRepeat {
    unsigned type;
    Repeat value;

    SavedRepeat(int id, Repeat*& top, Cursor position)
        : type(5), value(id, top, position) {}
};

struct RepeatStep;

struct SavedRun {
    unsigned type;
    unsigned count;
    const RepeatStep* repeat;
    Cursor position;

    SavedRun(unsigned type, unsigned count, const RepeatStep* repeat, Cursor position)
        : type(type), count(count), repeat(repeat), position(position) {}
};

struct SavedReturn {
    unsigned type;
    int id;
    const Step* continuation;
    Matches matches;

    SavedReturn(int id, const Step* continuation, const Matches& matches);
};

struct SavedBlock {
    unsigned type;
    StackBlock* block;
    unsigned* top;
    SavedBlock(StackBlock* block, unsigned* top) : type(6), block(block), top(top) {}
};

TH123_SIZE(SavedRun, 0x14);
TH123_SIZE(SavedReturn, 0x44);

TH123_SIZE(SavedCapture, 0x1c);
TH123_SIZE(SavedPosition, 0x10);
TH123_SIZE(SavedAssertion, 0x14);
TH123_SIZE(SavedRepeat, 0x1c);
TH123_SIZE(SavedBlock, 0x0c);

}
