#include "io/system.h"
#include <assert.h>
#include <cstring>
#include <stdexcept>
#include <string>

// The text optimization group also contains the font drawing helpers.
CSystem g_System;

static void TestGrowth(size_t length) {
    std::allocator<char> allocator;
    char* suffix = allocator.allocate(length);
    memset(suffix, 'x', length);
    std::string field = "ruby";
    field.append(suffix, length);
    allocator.deallocate(suffix, length);
    assert(field.size() == length + 4 && field.substr(4) == std::string(length, 'x'));

    const size_t old_size = field.size();
    field.append(field);
    assert(field.size() == 2 * old_size);
    assert(field.substr(0, old_size) == field.substr(old_size));
    field.erase(4);
    assert(field == "ruby");
}

static void TestExceptionText() {
    std::string text(96, 'a');
    try {
        throw std::logic_error(text);
    } catch (const std::logic_error& error) {
        std::logic_error copy(error);
        text.clear();
        assert(strlen(copy.what()) == 96 && !strcmp(copy.what(), error.what()));
    }
}

int main() {
    TestGrowth(11); // Exactly 15 characters fit in VC8's short string storage.
    TestGrowth(12);
    TestGrowth(96);
    TestExceptionText();
    return 0;
}
