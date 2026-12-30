#pragma once

#include "input/connection_tokens.h"
#include "pattern/shared.h"

namespace pattern {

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

TH123_SIZE(NamedGroup, 8);

struct SharedTraits {
    Traits* object;
    SharedCount count;

    SharedTraits() : object(NULL) {}
    explicit SharedTraits(Traits* traits);
};

}

namespace boost {
namespace re_detail {

template <>
class named_subexpressions_base<char> {
public:
    virtual int Resolve(const char* first, const char* last) const = 0;
    virtual int Resolve(int key) const = 0;
};

template <>
class named_subexpressions<char> : public named_subexpressions_base<char> {
public:
    typedef std::vector<pattern::NamedGroup> Table;
    Table groups;

    void Register(const char* first, const char* last, int index);

    virtual int Resolve(const char* first, const char* last) const;
    virtual int Resolve(int key) const;

private:
    static void InsertLast(Table::iterator first, Table::iterator last);
};

// Fields read through the compiled expression's shared pointer.
template <>
struct regex_data<char, pattern::NativeTraits> : named_subexpressions<char> {
    regex_data();
    explicit regex_data(const pattern::SharedTraits& traits)
        : characters(traits), source(NULL), length(0) {}

    pattern::SharedTraits characters;
    unsigned flags;
    int status;
    const char* source;
    unsigned length;
    unsigned capture_count;
    union {
        pattern::State* root;
        const pattern::Step* first_state;
    };
    unsigned restart;
    unsigned char start_map[256];
    unsigned nullable;
    pattern::StateBuffer states;
    unsigned word_class;
    pattern::Offsets capture_offsets;
    bool has_recursion;
};

}
}

namespace pattern {

TH123_SIZE(NamedGroups, 0x14);
TH123_SIZE(SharedTraits, 8);
TH123_OFFSET(Program, characters, 0x14);
TH123_OFFSET(Program, flags, 0x1c);
TH123_OFFSET(Program, states, 0x13c);
TH123_OFFSET(Program, word_class, 0x148);
TH123_OFFSET(Program, capture_offsets, 0x14c);
TH123_OFFSET(Program, has_recursion, 0x15c);
TH123_SIZE(Program, 0x160);

}
