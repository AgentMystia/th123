#include "io/system.h"
#include <assert.h>
#include <cstring>
#include <new>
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

static void TestStringBounds() {
    const std::string word = "snow";
    try {
        word.at(word.size());
        assert(false);
    } catch (const std::out_of_range& error) {
        assert(!strcmp(error.what(), "invalid string position"));
    }
    try {
        std::string field(word);
        field.append(std::string::npos, 'x');
        assert(false);
    } catch (const std::length_error& error) {
        assert(!strcmp(error.what(), "string too long"));
    }
}

static void TestExceptionTypes() {
    try {
        throw std::length_error("string length");
    } catch (const std::logic_error& error) {
        assert(dynamic_cast<const std::length_error*>(&error));
        assert(!dynamic_cast<const std::out_of_range*>(&error));
        assert(!strcmp(error.what(), "string length"));
    }

    // Exercise the allocation exception without exhausting the heap.
    try {
        throw std::bad_alloc();
    } catch (const std::exception& error) {
        const std::bad_alloc* allocation = dynamic_cast<const std::bad_alloc*>(&error);
        assert(allocation && !dynamic_cast<const std::logic_error*>(&error));
        std::bad_alloc copy(*allocation);
        assert(!strcmp(copy.what(), error.what()));
    }
}

int main() {
    TestGrowth(11); // Exactly 15 characters fit in VC8's short string storage.
    TestGrowth(12);
    TestGrowth(96);
    TestExceptionText();
    TestExceptionTypes();
    TestStringBounds();
    return 0;
}
