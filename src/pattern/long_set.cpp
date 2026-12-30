#include "pattern/compiler.h"

#include <algorithm>
#include <iterator>

namespace pattern {

static __forceinline unsigned ByteIndex(char ch) {
    return static_cast<unsigned char>(ch);
}

static __forceinline char LowerMember(const Traits& traits, const char& ch) {
    const CharacterTables* tables = traits.tables;
    return tables->lower[ByteIndex(ch)];
}

static __forceinline char ExactMember(const Traits& traits, char ch) {
    return traits.Translate(ch, false);
}

static __forceinline char* ReserveKey(unsigned bytes, StateBuffer* state) {
    StateBuffer& buffer = *state;
    return buffer.Append(bytes);
}

static __forceinline void AppendEquivalent(std::string& key, StateBuffer& storage) {
    char* data = ReserveKey(key.size() + 1, &storage);
    std::copy(key.begin(), key.end(), data);
    data[key.size()] = 0;
}

State* Compiler::AppendLongSet(const CharacterSet& set, LongSet*) {
    LongSet* result = static_cast<LongSet*>(Append(kLongSet, sizeof(LongSet)));
    result->singles = std::distance(set.singles.begin(), set.singles.end());
    result->ranges = unsigned(std::distance(set.ranges.begin(), set.ranges.end())) / 2;
    result->equivalents = std::distance(set.equivalents.begin(), set.equivalents.end());
    const unsigned classes = set.classes;
    result->classes = classes;
    const unsigned exclusions = set.excluded;
    result->exclusions = exclusions;
    if (program->flags & 0x100000) {
        if ((classes & lower_mask) == lower_mask ||
            (classes & upper_mask) == upper_mask) {
            result->classes |= alpha_mask;
        }
        if ((exclusions & lower_mask) == lower_mask ||
            (exclusions & upper_mask) == upper_mask) {
            result->exclusions |= alpha_mask;
        }
    }
    const bool negated = set.negated;
    result->negated = negated;
    const bool paired = set.has_pairs;
    result->single_character = !paired;
    // Appending keys may move the state buffer.
    unsigned offset = reinterpret_cast<char*>(result) - program->states.data;

    typedef CharacterSet::Entries::const_iterator Iterator;
    Iterator position;
    position = set.singles.begin();
    Iterator end = set.singles.end();
    while (position != end) {
        char* data = program->states.Append(position->second ? 3 : 2);
        data[0] = traits->Translate(position->first, ignore_case);
        if (position->second) {
            data[1] = traits->Translate(position->second, ignore_case);
            data[2] = 0;
        } else {
            data[1] = 0;
        }
        ++position;
    }

    position = set.ranges.begin();
    end = set.ranges.end();
    while (position != end) {
        const CharacterPair lowInput = *position;
        char low[2];
        const char lowFirst = lowInput.first;
        const Traits& lowTraits = *traits;
        low[0] = ignore_case ? LowerMember(lowTraits, lowFirst)
                             : ExactMember(lowTraits, lowFirst);
        low[1] = ignore_case ? LowerMember(lowTraits, lowInput.second)
                             : ExactMember(lowTraits, lowInput.second);
        ++position;

        const CharacterPair& highInput = *position;
        char high[2];
        const char highFirst = highInput.first;
        const Traits& highTraits = *traits;
        high[0] = ignore_case ? LowerMember(highTraits, highFirst)
                              : ExactMember(highTraits, highFirst);
        high[1] = ignore_case ? LowerMember(highTraits, highInput.second)
                              : ExactMember(highTraits, highInput.second);
        ++position;

        std::string lower;
        std::string upper;
        if (program->flags & 0x200000) {
            char left[3] = { low[0], low[1], 0 };
            char right[3] = { high[0], high[1], 0 };
            lower = traits->Transform(left, left[1] ? left + 2 : left + 1);
            upper = traits->Transform(right, right[1] ? right + 2 : right + 1);
            if (lower.empty()) {
                lower = std::string(1, '\0');
            }
            if (upper.empty()) {
                upper = std::string(1, '\0');
            }
        } else {
            if (low[1]) {
                lower.insert(lower.end(), low[0]);
                lower.insert(lower.end(), low[1]);
            } else {
                lower = std::string(1, low[0]);
            }
            if (high[1]) {
                upper.insert(upper.end(), high[0]);
                upper.insert(upper.end(), high[1]);
            } else {
                upper.insert(upper.end(), high[0]);
            }
        }
        if (upper < lower) {
            return NULL;
        }

        char* data = program->states.Append(lower.size() + upper.size() + 2);
        std::copy(lower.begin(), lower.end(), data);
        data[lower.size()] = 0;
        data += lower.size() + 1;
        std::copy(upper.begin(), upper.end(), data);
        data[upper.size()] = 0;
    }

    position = set.equivalents.begin();
    end = set.equivalents.end();
    while (position != end) {
        std::string equivalent;
        if (position->second) {
            char input[3] = { position->first, position->second, 0 };
            equivalent = traits->TransformPrimary(input, input + 2);
        } else {
            equivalent = traits->TransformPrimary(&position->first, &position->first + 1);
        }
        if (equivalent.empty()) {
            return NULL;
        }
        AppendEquivalent(equivalent, program->states);
        ++position;
    }

    result = reinterpret_cast<LongSet*>(program->states.data + offset);
    previous = result;
    return result;
}

}
