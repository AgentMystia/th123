#include <assert.h>
#include <stdexcept>
#include <vector>

int main() {
    // -1 is a real entry for stages without an alternate. Preserve it when
    // inserting a value taken from the same list during reallocation.
    std::vector<int> indices;
    indices.push_back(7);
    indices.push_back(-1);
    indices.insert(indices.begin(), indices.back());
    assert(indices.size() == 3 && indices[0] == -1 && indices[1] == 7 && indices[2] == -1);

    // Both long and short suffixes can be moved within the same allocation.
    indices.reserve(8);
    indices.insert(indices.begin() + 1, 1, indices.back());
    indices.insert(indices.end() - 1, 2, indices[2]);
    assert(indices.size() == 6 && indices[0] == -1 && indices[1] == -1);
    assert(indices[2] == 7 && indices[3] == 7 && indices[4] == 7 && indices[5] == -1);
    try {
        indices.insert(indices.begin(), indices.max_size(), indices.front());
        assert(false);
    } catch (const std::length_error&) {
    }
    assert(indices.size() == 6 && indices.front() == -1 && indices.back() == -1);
    // Menu indices use an unsigned vector in an ordinary /O2 caller. The
    // selected LTCG allocator must accept its count and type tag on the stack.
    std::vector<unsigned> entries;
    entries.push_back(3);
    entries.push_back(11);
    entries.reserve(12);
    assert(entries.capacity() >= 12 && entries.size() == 2);
    assert(entries[0] == 3 && entries[1] == 11);
    return 0;
}
