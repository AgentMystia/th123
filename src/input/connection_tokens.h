#pragma once

#include "layout.h"

#include <utility>
#include <vector>

namespace pattern {

typedef std::pair<unsigned, unsigned> CaptureOffsets;
typedef std::vector<CaptureOffsets> Offsets;

struct CharacterPair {
    char first;
    char second;

    CharacterPair(char first, char second = 0) : first(first), second(second) {}
    CharacterPair(const CharacterPair& other) : first(other.first), second(other.second) {}
};

struct CharacterSet {
    typedef std::vector<CharacterPair> Entries;

    Entries singles;
    Entries ranges;
    bool negated;
    bool has_pairs;
    unsigned classes;
    unsigned excluded;
    bool empty;
    Entries equivalents;

    CharacterSet();
    ~CharacterSet();
    void Add(const CharacterPair& entry);
    void AddRange(const CharacterPair& first, const CharacterPair& last);
    void AddEquivalent(const CharacterPair& entry);
};

TH123_SIZE(CharacterPair, 2);
TH123_OFFSET(CharacterSet, has_pairs, 0x21);
TH123_OFFSET(CharacterSet, empty, 0x2c);
TH123_OFFSET(CharacterSet, equivalents, 0x30);
TH123_SIZE(CharacterSet, 0x40);

}
