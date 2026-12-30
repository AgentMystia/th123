#include "pattern/compiler.h"

#include <algorithm>

namespace pattern {

struct ClassName {
    const char* first;
    const char* last;

    bool operator<(const ClassName& other) const {
        return std::lexicographical_compare(first, last, other.first, other.last);
    }

    bool operator==(const ClassName& other) const {
        return last - first == other.last - other.first && std::equal(first, last, other.first);
    }
};

// The one-letter aliases are slices of the same name buffer.
extern __declspec(selectany) const char class_text[] =
    "alnum" "alpha" "blank" "cntrl" "digit" "graph" "lower" "print"
    "punct" "space" "unicode" "upper" "v" "word" "xdigit";

extern __declspec(selectany) const ClassName class_names[] = {
    { class_text,      class_text +  5 }, // alnum
    { class_text +  5, class_text + 10 }, // alpha
    { class_text + 10, class_text + 15 }, // blank
    { class_text + 15, class_text + 20 }, // cntrl
    { class_text + 20, class_text + 21 }, // d
    { class_text + 20, class_text + 25 }, // digit
    { class_text + 25, class_text + 30 }, // graph
    { class_text + 29, class_text + 30 }, // h
    { class_text + 30, class_text + 31 }, // l
    { class_text + 30, class_text + 35 }, // lower
    { class_text + 35, class_text + 40 }, // print
    { class_text + 40, class_text + 45 }, // punct
    { class_text + 45, class_text + 46 }, // s
    { class_text + 45, class_text + 50 }, // space
    { class_text + 57, class_text + 58 }, // u
    { class_text + 50, class_text + 57 }, // unicode
    { class_text + 57, class_text + 62 }, // upper
    { class_text + 62, class_text + 63 }, // v
    { class_text + 63, class_text + 64 }, // w
    { class_text + 63, class_text + 67 }, // word
    { class_text + 67, class_text + 73 }  // xdigit
};

struct ClassRange {
    const ClassName* first;
    const ClassName* last;
};

__declspec(selectany) ClassRange class_range = { class_names, class_names + sizeof(class_names) / sizeof(ClassName) };

int ClassIndex(const char* first, const char* last) {
    ClassName key = { first, last };
    const ClassName* found = std::lower_bound(class_range.first, class_range.last, key);
    if (found != class_range.last && key == *found) {
        return found - class_names;
    }
    return -1;
}

}
