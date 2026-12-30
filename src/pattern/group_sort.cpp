#include "pattern/program.h"

#include <algorithm>
#include <climits>

using namespace pattern;

// New definitions precede older entries with the same key.
void NamedGroups::InsertLast(Table::iterator first, Table::iterator last) {
    if (first != last) {
        last = last - 1;
        while (last != first && !(*(last - 1) < *last)) {
            NamedGroup& current = *last;
            NamedGroup& previous = *(last - 1);
            std::swap(previous.index, current.index);
            std::swap(previous.key, current.key);
            --last;
        }
    }
}

void NamedGroups::Register(const char* first, const char* last, int index) {
    NamedGroup group;
    group.index = index;
    const unsigned hash = GroupHash(first, last);
    group.key = hash % (INT_MAX - 10001) + 10000;
    groups.push_back(group);
    InsertLast(groups.begin(), groups.end());
}
