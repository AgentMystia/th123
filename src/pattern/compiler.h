#pragma once

#include "pattern/program.h"

#include <map>
#include <string>

namespace pattern {

struct CharacterTables {
    unsigned unknown_00;
    unsigned char syntax[256];
    char lower[256];
    unsigned short classes[256];
    std::map<int, std::string> messages;
    std::map<std::string, unsigned> aliases;

    unsigned LookupClassExact(const char* first, const char* last) const;
    unsigned LookupClass(const char* first, const char* last) const;
    std::string Message(int code) const;
};

struct SharedTables {
    const CharacterTables* tables;
    SharedCount count;

    SharedTables() : tables(NULL) {}
};

SharedTables LocaleTables(unsigned long locale);

struct Traits : SharedTables {
    Traits() {}
    explicit Traits(unsigned long locale) : SharedTables(LocaleTables(locale)) {}

    char Translate(char ch, bool ignore_case) const {
        return ignore_case ? tables->lower[static_cast<unsigned char>(ch)] : ch;
    }
    std::string Message(int code) const;
    bool IsClass(char ch, unsigned mask) const;
    int Value(char ch, int radix) const;
    int Read(const char*& first, const char* last, int radix) const;
};

int ReadInteger(const char*& first, const char* last, int radix, const Traits& traits);

enum StateType {
    kStart = 0,
    kClose = 1,
    kLiteral = 2,
    kAccept = 6,
    kBackReference = 13,
    kLongSet = 14,
    kJump = 16,
    kAlternate = 17,
    kLoop = 18,
    kRepeatDot = 22,
    kRepeatLiteral = 23,
    kRepeatSet = 24,
    kRepeatLongSet = 25,
    kCondition = 27,
    kCase = 28
};

struct State {
    StateType type;
    unsigned next;
};

struct Literal : State {
    unsigned length;
    char* Text() { return reinterpret_cast<char*>(this + 1); }
};

struct BackReference : State {
    unsigned index;
    bool ignore_case;
};

struct Jump : State {
    unsigned target;
};

struct Alternate : Jump {
    unsigned char unknown_0c[0x104];
};

struct Case : State {
    bool ignore_case;
};

struct CompilerState {
    explicit CompilerState(Program& output);

    Program* program;
    const Traits* traits;
    State* previous;
    bool ignore_case;
    unsigned unknown_10;
    bool has_back_reference;
    unsigned unknown_18;
    unsigned unknown_1c;
    unsigned unknown_20;
    unsigned unknown_24;
    bool unknown_28;
    unsigned word_mask;
    unsigned space_mask;
    unsigned lower_mask;
    unsigned upper_mask;
    unsigned alpha_mask;
};

struct Compiler : CompilerState {
    explicit Compiler(Program& output)
        : CompilerState(output), captures(0), capture_base(-1), max_captures(0),
          unknown_5c(0), branch(0), restore_case(false) {}

    bool (Compiler::*read_one)();
    const char* first;
    const char* last;
    const char* current;
    unsigned captures;
    int capture_base;
    unsigned max_captures;
    unsigned unknown_5c;
    unsigned branch;
    bool restore_case;
    std::vector<long> jumps;

    const Traits& GetTraits() const { return *program->characters.object; }
    void Fail(int code, unsigned position);
    State* Append(StateType type, unsigned size);
    State* Insert(unsigned offset, StateType type, unsigned size);
    void AppendLiteral(char ch);
    bool AddAlternate();
    bool CloseAlternates(long offset);
    bool ParseLiteral();
    bool ParsePerl();
    bool ParseBasic();
    void Parse(const char* start, const char* end, unsigned flags);
    void Finalize(const char* start, const char* end);

    void Link() {
        program->states.Align();
        if (previous) {
            previous->next = program->states.data + program->states.Size()
                           - reinterpret_cast<char*>(previous);
        }
    }
};

TH123_SIZE(SharedTables, 8);
TH123_SIZE(Traits, 8);
TH123_OFFSET(CharacterTables, lower, 0x104);
TH123_OFFSET(CharacterTables, messages, 0x404);
TH123_OFFSET(CharacterTables, aliases, 0x410);
TH123_SIZE(State, 8);
TH123_SIZE(Literal, 12);
TH123_SIZE(BackReference, 16);
TH123_SIZE(Alternate, 0x110);
TH123_SIZE(Case, 12);
TH123_SIZE(CompilerState, 0x40);
TH123_OFFSET(CompilerState, has_back_reference, 0x14);
TH123_OFFSET(Compiler, read_one, 0x40);
TH123_OFFSET(Compiler, first, 0x44);
TH123_OFFSET(Compiler, jumps, 0x68);

}
