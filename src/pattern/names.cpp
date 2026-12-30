#include "pattern/program.h"

#include <algorithm>
#include <climits>

namespace pattern {

unsigned GroupHash(const char* first, const char* last) {
    unsigned hash = 0;
    for (; first != last; ++first) {
        hash ^= *first + 0x9e3779b9u + (hash << 6) + (hash >> 2);
    }
    return hash;
}

unsigned GroupKey(const char* first, const char* last) {
    const unsigned hash = GroupHash(first, last);
    return hash % (INT_MAX - 10001) + 10000;
}

}

using namespace pattern;

int NamedGroups::Resolve(int key) const {
    NamedGroup group = { 0, static_cast<unsigned>(key) };
    Table::const_iterator it = std::lower_bound(groups.begin(), groups.end(), group);
    if (it != groups.end() && it->key == group.key) {
        return it->index;
    }
    return -1;
}

int NamedGroups::Resolve(const char* first, const char* last) const {
    NamedGroup group;
    group.index = 0;
    group.key = GroupKey(first, last);
    Table::const_iterator it = std::lower_bound(groups.begin(), groups.end(), group);
    if (it != groups.end() && it->key == group.key) {
        return it->index;
    }
    return -1;
}
