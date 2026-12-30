#pragma once

#include "input/connection_matcher.h"
#include "pattern/compiler.h"

namespace pattern {

// Finalization replaces offsets in the compiler's state buffer with pointers.
struct Step {
    StateType type;
    const Step* next;
};

struct TextStep : Step {
    unsigned length;
    const char* Text() const { return reinterpret_cast<const char*>(this + 1); }
};

struct GroupStep : Step {
    int index;
    bool ignore_case;
};

struct SetStep : Step {
    unsigned char members[256];
};

struct BranchStep : Step {
    const Step* target;
};

struct DotStep : Step {
    unsigned char mask;
};

struct CaseStep : Step {
    bool ignore_case;
};

struct Backstep : Step {
    int count;
};

struct SplitStep : BranchStep {
    unsigned char map[256];
    unsigned nullable;
};

struct RepeatStep : SplitStep {
    unsigned minimum;
    unsigned maximum;
    int id;
    bool leading;
    bool greedy;
};

Cursor __fastcall TestLongSet(const Step* set, Cursor first, Cursor last,
                              const Program* expression, bool ignore_case);

TH123_OFFSET(RepeatStep, minimum, 0x110);
TH123_OFFSET(RepeatStep, leading, 0x11c);
TH123_SIZE(Step, 8);
TH123_SIZE(TextStep, 12);
TH123_SIZE(SetStep, 0x108);

}
