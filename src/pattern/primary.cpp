#include "pattern/compiler.h"

using namespace pattern;

std::string CharacterTables::Primary(const char* first, const char* last) const {
    std::string key;
    switch (sort_format) {
    case kSimple:
    case kUnknown:
        key.assign(first, last);
        for (unsigned i = 0; i < key.size(); ++i) {
            const char folded = lower[static_cast<unsigned char>(key[i])];
            key[i] = folded;
        }
        key = Transform(&*key.begin(), &*key.begin() + key.size());
        break;
    case kFixed:
        key = Transform(first, last);
        key.erase(sort_marker);
        break;
    case kDelimited: {
        key = Transform(first, last);
        unsigned i = 0;
        while (i < key.size() && key[i] != sort_marker) {
            ++i;
        }
        key.erase(i);
        break;
    }
    }
    // Equivalence entries always occupy at least one byte.
    if (key.empty()) {
        key = std::string(1, '\0');
    }
    return key;
}
