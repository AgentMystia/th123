#include "pattern/compiler.h"

#include <string.h>

namespace pattern {

static __forceinline char FoldMember(const Traits& traits, char ch, bool ignore_case) {
    if (!ignore_case) {
        return ch;
    }
    const CharacterTables* tables = traits.tables;
    return tables->lower[static_cast<unsigned char>(ch)];
}

State* Compiler::AppendSmallSet(const CharacterSet& set, SmallSet*) {
    SmallSet* result = static_cast<SmallSet*>(Append(kSet, sizeof(SmallSet)));
    const bool negate = set.negated;
    memset(result->members, 0, sizeof result->members);

    typedef CharacterSet::Entries::const_iterator Iterator;
    Iterator position;
    Iterator end;
    position = set.singles.begin();
    end = set.singles.end();
    // Distinct input bytes can fold to the same member.
    while (position != end) {
        for (unsigned i = 0; i < 256; ++i) {
            char value = traits->Translate(static_cast<char>(i), ignore_case);
            if (value == FoldMember(*traits, position->first, ignore_case)) {
                result->members[i] = 1;
            }
        }
        ++position;
    }

    position = set.ranges.begin();
    end = set.ranges.end();
    while (position != end) {
        unsigned char low = FoldMember(*traits, position->first, ignore_case);
        ++position;
        unsigned char high = FoldMember(*traits, position->first, ignore_case);
        ++position;
        if (Flags() & 0x200000) {
            char input[2] = { static_cast<char>(low), 0 };
            std::string lower = traits->Transform(input, input + 1);
            input[0] = static_cast<char>(high);
            std::string upper = traits->Transform(input, input + 1);
            if (upper < lower) {
                return NULL;
            }
            for (unsigned i = 0; i < 256; ++i) {
                input[0] = static_cast<char>(i);
                std::string key = traits->Transform(input, input + 1);
                if (key >= lower && upper >= key) {
                    result->members[i] = 1;
                }
            }
        } else {
            if (high < low) {
                return NULL;
            }
            memset(result->members + low, 1, high - low + 1);
        }
    }

    unsigned classes = set.classes;
    if ((Flags() & 0x100000) &&
        ((classes & lower_mask) == lower_mask || (classes & upper_mask) == upper_mask)) {
        classes |= alpha_mask;
    }
    if (classes) {
        for (unsigned i = 0; i < 256; ++i) {
            if (traits->IsClass(static_cast<char>(i), classes)) {
                result->members[i] = 1;
            }
        }
    }

    // A negated class contributes the complement of its own mask.
    unsigned excluded = set.excluded;
    if ((Flags() & 0x100000) &&
        ((excluded & lower_mask) == lower_mask || (excluded & upper_mask) == upper_mask)) {
        excluded |= alpha_mask;
    }
    if (excluded) {
        for (unsigned i = 0; i < 256; ++i) {
            if (!traits->IsClass(static_cast<char>(i), excluded)) {
                result->members[i] = 1;
            }
        }
    }

    position = set.equivalents.begin();
    end = set.equivalents.end();
    while (position != end) {
        std::string equivalent;
        equivalent = traits->TransformPrimary(&position->first, &position->first + 1);
        if (equivalent.empty()) {
            return NULL;
        }
        for (unsigned i = 0; i < 256; ++i) {
            char input[2] = { static_cast<char>(i), 0 };
            std::string key = traits->TransformPrimary(input, input + 1);
            if (equivalent == key) {
                result->members[i] = 1;
            }
        }
        ++position;
    }

    if (negate) {
        for (unsigned i = 0; i < 256; ++i) {
            result->members[i] = !result->members[i];
        }
    }
    return result;
}

}
