#include "input/connection_steps.h"

namespace pattern {

static __forceinline char TranslateMember(const Traits& traits, char ch, bool ignore_case) {
    if (ignore_case) {
        const CharacterTables* tables = traits.tables;
        return tables->lower[static_cast<unsigned char>(ch)];
    }
    return ch;
}

static __forceinline char LowerMember(const Traits& traits, const char& ch) {
    const CharacterTables* tables = traits.tables;
    return tables->lower[static_cast<unsigned char>(ch)];
}

static __forceinline bool IsNul(const std::string& text) {
    return text.empty() || (text.size() == 1 && !text[0]);
}

template <class Iterator>
Iterator __fastcall TestLongSet(Iterator first, Iterator last, const LongSet* set,
                                 const Program* expression, bool ignore_case) {
    const char* key = reinterpret_cast<const char*>(set + 1);
    if (first == last) {
        return first;
    }
    const Traits& traits = *expression->characters.object;
    unsigned i;
    for (i = 0; i < set->singles; ++i) {
        Iterator current = first;
        if (!*key) {
            if (TranslateMember(traits, *current, ignore_case) == *key) {
                return set->negated ? first : (current == first ? ++first : current);
            }
            while (!*key) {
                ++key;
            }
        } else {
            while (*key && current != last && TranslateMember(traits, *current, ignore_case) == *key) {
                ++key;
                ++current;
            }
            if (!*key) {
                return set->negated ? first : (current == first ? ++first : current);
            }
            const char* next = key;
            while (*next) {
                ++next;
            }
            key = next + 1;
        }
    }
    const char raw = *first;
    char ch = ignore_case ? LowerMember(traits, raw) : raw;
    if (set->ranges || set->equivalents) {
        std::string value;
        if (set->ranges) {
            if (!(expression->flags & 0x200000)) {
                value = ch;
            } else {
                char text[2] = { ch, 0 };
                value = traits.Transform(text, text + 1);
            }
            for (i = 0; i < set->ranges; ++i) {
                if ((!*key && IsNul(value)) || value >= key) {
                    while (*++key) {
                    }
                    ++key;
                    if ((!*key && IsNul(value)) || value <= key) {
                        return set->negated ? first : ++first;
                    }
                } else {
                    while (*++key) {
                    }
                    ++key;
                }
                while (*++key) {
                }
                ++key;
            }
        }
        if (set->equivalents) {
            char text[2] = { ch, 0 };
            value = traits.TransformPrimary(text, text + 1);
            for (i = 0; i < set->equivalents; ++i) {
                if ((!*key && IsNul(value)) || value == key) {
                    return set->negated ? first : ++first;
                }
                while (*++key) {
                }
                ++key;
            }
        }
    }
    if (traits.IsClass(ch, set->classes) == true) {
        return set->negated ? first : ++first;
    }
    if (set->exclusions && traits.IsClass(ch, set->exclusions) == false) {
        return set->negated ? first : ++first;
    }
    return set->negated ? ++first : first;
}

template const char* __fastcall TestLongSet(const char*, const char*, const LongSet*, const Program*, bool);
template Cursor __fastcall TestLongSet(Cursor, Cursor, const LongSet*, const Program*, bool);

}
