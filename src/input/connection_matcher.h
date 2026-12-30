#pragma once

#include "input/connection_pattern.h"
#include <stdexcept>

namespace pattern {

typedef std::string::const_iterator Cursor;

enum SyntaxOptions {
    kFailed = 0x80000,
    kIgnoreCase = 0x100000
};

enum MatchMode {
    kPerl = 0x10000,
    kPosix = 0x20000
};

// Fields read through the compiled expression's shared pointer.
struct Program {
    unsigned char unknown_00[0x14];
    void* traits;
    unsigned unknown_18;
    unsigned flags;
    int status;
    unsigned unknown_24;
    unsigned length;
    unsigned capture_count;
    const void* first_state;
    unsigned char unknown_34[0x114];
    unsigned word_class;
};

struct MatchOwner {
    Matches* value;
    MatchOwner() : value(NULL) {}
    ~MatchOwner() { delete value; }
};

struct Repeat {
    Repeat** head;
    Repeat* previous;
    int id;
    int count;
    Cursor position;

    explicit Repeat(Repeat*& top) {
        head = &top;
        previous = NULL;
        id = -1;
        count = 0;
    }
    ~Repeat() {
        if (previous) {
            *head = previous;
        }
    }
};

struct SavedMatch {
    unsigned unknown_00[2];
    Matches matches;
    unsigned unknown_40;
};

struct Matcher {
    Matcher(Cursor first, Cursor last, Matches& output, const Expression& expression,
            unsigned flags, Cursor base);
    ~Matcher();
    bool Find();

    void Initialize(const Expression& expression, unsigned flags);
    void SetStepLimit(int);
    bool FindNext();

    Matches& output;
    MatchOwner temporary;
    Matches* active;
    Cursor first;
    Cursor last;
    Cursor position;
    Cursor restart;
    Cursor prefix;
    Cursor base;
    const Expression& expression;
    void* traits;
    const void* state;
    unsigned flags;
    unsigned unknown_4c;
    unsigned __int64 steps;
    unsigned __int64 max_steps;
    bool ignore_case;
    bool unknown_61;
    bool unknown_62;
    bool partial;
    Repeat* repeat;
    Repeat root;
    unsigned word_class;
    unsigned char dot_mask;
    SavedMatch saved[50];
    int saved_count;
    void* stack;
    void* stack_top;
    void* stack_end;
    int blocks_left;
};

__declspec(noreturn) void ThrowInvalid(const std::invalid_argument& error);

TH123_OFFSET(Program, flags, 0x1c);
TH123_OFFSET(Program, word_class, 0x148);
TH123_SIZE(SavedMatch, 0x44);
TH123_OFFSET(Matcher, position, 0x1c);
TH123_OFFSET(Matcher, root, 0x68);
TH123_OFFSET(Matcher, saved, 0x88);
TH123_OFFSET(Matcher, blocks_left, 0xde0);
TH123_SIZE(Matcher, 0xde8);

}
