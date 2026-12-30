#pragma once

#include "input/connection_pattern.h"
#include "pattern/program.h"
#include "pattern/stack_pool.h"
#include <stdexcept>

namespace pattern {

typedef std::string::const_iterator Cursor;

enum SyntaxOptions {
    kFailed = 0x80000,
    kIgnoreCase = 0x100000
};

enum MatchMode {
    kNotLineStart = 1,
    kNotLineEnd = 2,
    kNotBufferStart = 4,
    kNotBufferEnd = 8,
    kNotWordStart = 0x10,
    kNotWordEnd = 0x20,
    kNoNullDot = 0x80,
    kPreviousAvailable = 0x100,
    kInitialized = 0x200,
    kAnyMatch = 0x400,
    kNotEmpty = 0x800,
    kContinuous = 0x1000,
    kAllowPartial = 0x2000,
    kNotInitialEmpty = 0x4000,
    kWholeBuffer = 0x8000,
    kPerl = 0x10000,
    kPosix = 0x20000,
    kNoGroups = 0x40000,
    kSingleLine = 0x100000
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

    Repeat(int id, Repeat*& top, Cursor position);
    explicit Repeat(Repeat*& top) {
        head = &top;
        previous = NULL;
        id = -1;
        count = 0;
    }
    void CheckProgress(const Cursor& current, unsigned maximum) {
        bool same = false;
        if (count) {
            same = current == position;
        }
        if (same) {
            count = maximum;
        } else {
            position = current;
        }
    }
    ~Repeat() {
        if (previous) {
            *head = previous;
        }
    }
};

struct SavedMatch {
    int id;
    const Step* continuation;
    Matches matches;
    unsigned unknown_40;
};

struct RepeatStep;

struct Matcher {
    Matcher(Cursor first, Cursor last, Matches& output, const Expression& expression,
            unsigned flags, Cursor base);
    ~Matcher();
    bool Find();

    void Initialize(const Expression& expression, unsigned flags);
    void SetStepLimit(int);
    typedef bool (Matcher::*StartMethod)();
    typedef bool (Matcher::*UnwindMethod)(bool);
    bool FindNext();
    bool Unwind(bool matched);
    bool UnwindEnd(bool);
    bool UnwindCapture(bool matched);
    bool UnwindStop(bool);
    bool UnwindAssertion(bool matched);
    bool UnwindAlternative(bool matched);
    bool UnwindRepeat(bool);
    bool UnwindBlock(bool);
    bool UnwindLazy(bool matched);
    bool UnwindSave(bool matched);

    void ExtendStack();
    void PushCapture(unsigned index, const Capture& value);
    void PushAssertion(const Step* next, bool positive);
    void PushAlternative(const Step* next);
    void PushRepeat(int id, Repeat*& top);
    void PushRun(unsigned count, const RepeatStep* repeat, Cursor position, unsigned type);
    void PushLazy(const Step* next);
    void PushReturn(int id, const Step* next, const Matches& matches);
    template<class Record> Record* Reserve() {
        Record* next = reinterpret_cast<Record*>(stack_top) - 1;
        if (reinterpret_cast<unsigned*>(next) < reinterpret_cast<unsigned*>(stack)) {
            ExtendStack();
            next = reinterpret_cast<Record*>(stack_top) - 1;
        }
        return next;
    }
    bool UnwindGreedy(bool matched);
    bool UnwindDot(bool matched);
    bool UnwindAny(bool matched);
    bool UnwindLiteral(bool matched);
    bool UnwindSet(bool matched);
    bool UnwindLongSet(bool matched);
    bool UnwindRestore(bool matched);
    bool MatchStates();
    bool StepOpen();
    bool StepClose();
    bool StepAccept();
    bool StepCondition();
    bool StepLiteral();
    bool StepLongSet();
    bool StepLineStart();
    bool StepLineEnd();
    bool StepDot();
    bool StepBoundary();
    bool StepInside();
    bool StepWordStart();
    bool StepWordEnd();
    bool StepBegin();
    bool StepEnd();
    bool StepBackRef();
    bool StepSet();
    bool StepJump();
    bool StepGrapheme();
    bool StepSoftEnd();
    bool StepRestart();
    bool StepBackstep();
    bool StepCase();
    bool StepFork();
    bool StepLoop();
    bool StepRecurse();
    bool StepRepeatDot();
    bool StepRepeatLiteral();
    bool StepRepeatSet();
    bool StepRepeatLongSet();
    bool RepeatAny();
    bool RepeatDot();

    bool SearchFromStart();
    bool SearchWord();
    bool SearchLine();
    bool SearchBuffer();
    bool TryMatch();
    bool Unsupported();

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
    const Traits* traits;
    const Step* state;
    unsigned flags;
    unsigned unknown_4c;
    unsigned __int64 steps;
    unsigned __int64 max_steps;
    bool ignore_case;
    bool partial_match;
    bool matched;
    bool independent;
    Repeat* repeat;
    Repeat root;
    unsigned word_class;
    unsigned char dot_mask;
    SavedMatch saved[50];
    int saved_count;
    StackBlock* stack;
    unsigned* stack_top;
    bool unwinding;
    int blocks_left;
};

extern const Matcher::StartMethod starts[7];
extern const Matcher::StartMethod state_methods[30];
void MatchError(const Traits& traits, int code);
void __fastcall RaiseRuntime(const std::runtime_error& error);
extern const Matcher::UnwindMethod unwind_methods[16];

__declspec(noreturn) void ThrowInvalid(const std::invalid_argument& error);

TH123_SIZE(SavedMatch, 0x44);
TH123_OFFSET(Matcher, position, 0x1c);
TH123_OFFSET(Matcher, root, 0x68);
TH123_OFFSET(Matcher, saved, 0x88);
TH123_OFFSET(Matcher, stack, 0xdd4);
TH123_OFFSET(Matcher, unwinding, 0xddc);
TH123_OFFSET(Matcher, blocks_left, 0xde0);
TH123_SIZE(Matcher, 0xde8);

}
