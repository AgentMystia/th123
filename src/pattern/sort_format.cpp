#include "pattern/compiler.h"

namespace pattern {

unsigned CountMarker(const std::string& key, char marker) {
    unsigned count = 0;
    for (unsigned i = 0; i < key.size(); ++i) {
        if (key[i] == marker) {
            ++count;
        }
    }
    return count;
}

CharacterTables::SortFormat DetectSortFormat(const CharacterTables& tables, char& marker) {
    char small[2] = { 'a', 0 };
    std::string lower = tables.Transform(small, small + 1);
    if (lower == small) {
        marker = 0;
        return CharacterTables::kSimple;
    }

    char capital[2] = { 'A', 0 };
    std::string upper = tables.Transform(capital, capital + 1);
    char punctuation[2] = { ';', 0 };
    std::string other = tables.Transform(punctuation, punctuation + 1);

    int position = 0;
    while (position <= static_cast<int>(lower.size()) &&
           position <= static_cast<int>(upper.size()) &&
           lower[position] == upper[position]) {
        ++position;
    }
    --position;
    if (position < 0) {
        marker = 0;
        return CharacterTables::kUnknown;
    }

    char separator = lower[position];
    if (position && CountMarker(lower, separator) == CountMarker(upper, separator) &&
        CountMarker(lower, separator) == CountMarker(other, separator)) {
        marker = separator;
        return CharacterTables::kDelimited;
    }
    if (lower.size() == upper.size() && lower.size() == other.size()) {
        marker = static_cast<char>(++position);
        return CharacterTables::kFixed;
    }
    marker = 0;
    return CharacterTables::kUnknown;
}

}
