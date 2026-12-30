#include "pattern/compiler.h"

#include <windows.h>

namespace pattern {

std::string __fastcall MakeSortKey(unsigned long locale, const char* first, const char* last) {
    int length = LCMapStringA(locale, LCMAP_SORTKEY, first, last - first, NULL, 0);
    if (!length) {
        return std::string(first, last);
    }
    // Keep one extra byte and strip every trailing zero after mapping.
    ++length;
    std::string key(length, '\0');
    int count = LCMapStringA(locale, LCMAP_SORTKEY, first, last - first, &*key.begin(), length);
    if (count > static_cast<int>(key.size())) {
        return std::string(first, last);
    }
    while (!key.empty() && !key[key.size() - 1]) {
        key.erase(key.size() - 1);
    }
    return key;
}

}
