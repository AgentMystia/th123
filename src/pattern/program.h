#pragma once

#include "input/connection_tokens.h"
#include "pattern/shared.h"

namespace pattern {

struct Traits;
struct Step;
struct State;

struct StateBuffer {
    char* end;
    char* data;
    char* position;

    StateBuffer() { end = data = position = NULL; }
    ~StateBuffer() { ::operator delete(data); }

    unsigned Size() const { return position - data; }
    void Align() { position = data + ((Size() + 3) & ~3u); }
    void __fastcall Expand(unsigned size);
    char* __fastcall Insert(unsigned offset, unsigned size);
    char* Append(unsigned size) {
        if (unsigned(end - position) < size) {
            Expand(Size() + size);
        }
        char* result = position;
        position += size;
        return result;
    }

private:
    StateBuffer(const StateBuffer&);
    StateBuffer& operator=(const StateBuffer&);
};

struct NamedGroup {
    int index;
    unsigned key;

    bool operator<(const NamedGroup& other) const { return key < other.key; }
};

unsigned GroupHash(const char* first, const char* last);
unsigned GroupKey(const char* first, const char* last);

struct NamedGroupsBase {
    virtual int Resolve(const char* first, const char* last) const = 0;
    virtual int Resolve(int key) const = 0;
};

struct NamedGroups : NamedGroupsBase {
    typedef std::vector<NamedGroup> Table;
    Table groups;

    void Register(const char* first, const char* last, int index);

    virtual int Resolve(const char* first, const char* last) const;
    virtual int Resolve(int key) const;
};

TH123_SIZE(NamedGroup, 8);
TH123_SIZE(NamedGroups, 0x14);

struct SharedTraits {
    Traits* object;
    SharedCount count;

    SharedTraits() : object(NULL) {}
    explicit SharedTraits(Traits* traits);
};

// Fields read through the compiled expression's shared pointer.
struct Program : NamedGroups {
    Program();
    explicit Program(const SharedTraits& traits) : characters(traits), source(NULL), length(0) {}

    SharedTraits characters;
    unsigned flags;
    int status;
    const char* source;
    unsigned length;
    unsigned capture_count;
    union {
        State* root;
        const Step* first_state;
    };
    unsigned restart;
    unsigned char start_map[256];
    unsigned nullable;
    StateBuffer states;
    unsigned word_class;
    Offsets capture_offsets;
    bool has_recursion;
};

TH123_SIZE(SharedTraits, 8);
TH123_OFFSET(Program, characters, 0x14);
TH123_OFFSET(Program, flags, 0x1c);
TH123_OFFSET(Program, states, 0x13c);
TH123_OFFSET(Program, word_class, 0x148);
TH123_OFFSET(Program, capture_offsets, 0x14c);
TH123_OFFSET(Program, has_recursion, 0x15c);
TH123_SIZE(Program, 0x160);

}
