#pragma once

#include "input/connection_tokens.h"

namespace pattern {

struct Traits;
struct Step;

struct StateBuffer {
    char* end;
    char* data;
    char* position;

    StateBuffer() : end(NULL), data(NULL), position(NULL) {}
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

struct NamedGroups {
    typedef std::vector<NamedGroup> Table;
    Table groups;

    virtual int Resolve(const char* first, const char* last) const;
    virtual int Resolve(int key) const;
};

TH123_SIZE(NamedGroup, 8);
TH123_SIZE(NamedGroups, 0x14);

// Fields read through the compiled expression's shared pointer.
struct Program : NamedGroups {
    Traits* traits;
    unsigned unknown_18;
    unsigned flags;
    int status;
    unsigned unknown_24;
    unsigned length;
    unsigned capture_count;
    const Step* first_state;
    unsigned restart;
    unsigned char start_map[256];
    unsigned nullable;
    StateBuffer states;
    unsigned word_class;
    Offsets capture_offsets;
};

TH123_OFFSET(Program, flags, 0x1c);
TH123_OFFSET(Program, states, 0x13c);
TH123_OFFSET(Program, word_class, 0x148);
TH123_OFFSET(Program, capture_offsets, 0x14c);

}
