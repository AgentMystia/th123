#include "input/connection_tokens.h"

template void pattern::Offsets::push_back(const pattern::CaptureOffsets&);

namespace pattern {

CharacterSet::CharacterSet() {
    negated = false;
    has_pairs = false;
    classes = 0;
    excluded = 0;
    empty = true;
}

CharacterSet::~CharacterSet() {}

void CharacterSet::Add(const CharacterPair& entry) {
    singles.insert(singles.end(), entry);
    if (entry.second) {
        has_pairs = true;
    }
    empty = false;
}

void CharacterSet::AddRange(const CharacterPair& first, const CharacterPair& last) {
    ranges.insert(ranges.end(), first);
    ranges.insert(ranges.end(), last);
    if (first.second) {
        has_pairs = true;
        Add(first);
    }
    if (last.second) {
        has_pairs = true;
        Add(last);
    }
    empty = false;
}

void CharacterSet::AddEquivalent(const CharacterPair& entry) {
    equivalents.insert(equivalents.end(), entry);
    if (entry.second) {
        has_pairs = true;
        Add(entry);
    }
    empty = false;
}

}
