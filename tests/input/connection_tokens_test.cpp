#include "input/connection_tokens.h"
#include <assert.h>

using namespace pattern;

static void CheckSingles() {
    CharacterSet set;
    assert(set.empty && !set.negated && !set.has_pairs);
    assert(set.classes == 0 && set.excluded == 0);
    assert(set.singles.empty() && set.ranges.empty() && set.equivalents.empty());

    set.Add(CharacterPair('a'));
    assert(!set.empty && !set.has_pairs);
    assert(set.singles.size() == 1 && set.singles[0].first == 'a');
    assert(set.singles[0].second == 0);
    set.Add(CharacterPair('b', 'c'));
    set.Add(CharacterPair('d'));
    assert(set.has_pairs && set.singles.size() == 3);
    assert(set.singles[1].first == 'b' && set.singles[1].second == 'c');
    assert(set.singles[2].first == 'd' && set.singles[2].second == 0);
}

static void CheckRanges() {
    CharacterSet set;
    set.AddRange(CharacterPair('0'), CharacterPair('9'));
    assert(!set.empty && !set.has_pairs);
    assert(set.singles.empty() && set.ranges.size() == 2);

    set.AddRange(CharacterPair('a', 'b'), CharacterPair('c'));
    set.AddRange(CharacterPair('d'), CharacterPair('e', 'f'));
    assert(set.has_pairs && set.singles.size() == 2 && set.ranges.size() == 6);
    assert(set.singles[0].first == 'a' && set.singles[0].second == 'b');
    assert(set.singles[1].first == 'e' && set.singles[1].second == 'f');
    assert(set.ranges[0].first == '0' && set.ranges[1].first == '9');
    assert(set.ranges[2].second == 'b' && set.ranges[3].first == 'c');
    assert(set.ranges[4].first == 'd' && set.ranges[5].second == 'f');

    set.AddRange(CharacterPair('g', 'h'), CharacterPair('i', 'j'));
    assert(set.singles.size() == 4 && set.ranges.size() == 8);
    assert(set.singles[2].first == 'g' && set.singles[3].second == 'j');
}

static void CheckEquivalents() {
    CharacterSet set;
    set.AddEquivalent(CharacterPair('x'));
    assert(!set.empty && !set.has_pairs);
    assert(set.singles.empty() && set.equivalents.size() == 1);

    set.AddEquivalent(CharacterPair('y', 'z'));
    assert(set.has_pairs && set.singles.size() == 1 && set.equivalents.size() == 2);
    assert(set.singles[0].first == 'y' && set.singles[0].second == 'z');
    assert(set.equivalents[0].first == 'x' && set.equivalents[1].second == 'z');
}

static void CheckOffsets() {
    Offsets offsets;
    for (unsigned i = 0; i < 64; ++i) {
        offsets.push_back(CaptureOffsets(2 * i, 2 * i + 1));
    }
    assert(offsets.size() == 64);
    for (unsigned i = 0; i < offsets.size(); ++i) {
        assert(offsets[i].first == 2 * i && offsets[i].second == 2 * i + 1);
    }
}

int main() {
    CheckSingles();
    CheckRanges();
    CheckEquivalents();
    CheckOffsets();
    return 0;
}
