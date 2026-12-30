#include "io/system.h"
#include <assert.h>
#include <cstdlib>
#include <cstring>
#include <malloc.h>
#include <new>
#include <stdexcept>
#include <string>
#include <typeinfo>

// The text optimization group also contains the font drawing helpers.
CSystem g_System;

static void TestBufferMoves() {
    char source[2048], buffer[2056];
    for (size_t i = 0; i < sizeof(source); ++i)
        source[i] = static_cast<char>('a' + i % 26);

    // Include short tails, unaligned starts, and the larger block-copy path.
    const char* (__cdecl* volatile find)(const char*, int) = strchr;
    const size_t lengths[] = {0, 1, 3, 4, 15, 16, 31, 255, 2048};
    for (size_t i = 0; i < sizeof(lengths) / sizeof(lengths[0]); ++i) {
        size_t n = lengths[i];
        assert(memset(buffer, 0, sizeof(buffer)) == buffer);
        assert(memcpy(buffer + 1, source, n) == buffer + 1);
        assert(!memcmp(buffer + 1, source, n));
        assert(strlen(buffer + 1) == n);
        assert(find(buffer + 1, 0) == buffer + 1 + n);
        assert(find(buffer + 1, 'a') == (n ? buffer + 1 : NULL));
        assert(!find(buffer + 1, ':'));
        assert(memchr(buffer + 1, 0, n) == NULL);
        assert(memchr(buffer + 1, 0, n + 1) == buffer + n + 1);
        assert(memmove(buffer + 4, buffer + 1, n) == buffer + 4);
        assert(!memcmp(buffer + 4, source, n));
        assert(memmove(buffer + 1, buffer + 4, n) == buffer + 1);
        assert(!memcmp(buffer + 1, source, n));
        assert(!buffer[0] && !buffer[n + 4]);
    }

    const char path[] = "profile/player.1.pf";
    assert(!strcmp(strrchr(path, '.'), ".pf"));
    assert(strrchr(path, '/') == path + 7);
    assert(strrchr(path, 0) == path + sizeof(path) - 1);
    assert(!strrchr(path, ':'));
}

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

static void TestExceptionStorage() {
    const std::exception empty;
    assert(!strcmp(empty.what(), "Unknown exception"));

    // VC8's two message constructors distinguish owned and borrowed text.
    char text[] = "resource";
    const std::exception owned(text);
    const std::exception copy(owned);
    text[0] = 'R';
    assert(!strcmp(owned.what(), "resource"));
    assert(!strcmp(copy.what(), "resource") && copy.what() != owned.what());

    const std::exception borrowed(text, 1);
    const std::exception alias(borrowed);
    assert(alias.what() == text && borrowed.what() == text);
}

static void TestExceptionTypes() {
    bool rethrown = false;
    try {
        try {
            throw std::length_error("string length");
        } catch (const std::logic_error& error) {
            assert(typeid(error) == typeid(std::length_error));
            assert(dynamic_cast<const std::length_error*>(&error));
            assert(!dynamic_cast<const std::out_of_range*>(&error));
            rethrown = true;
            throw;
        }
    } catch (std::logic_error copy) {
        // A by-value catch copies just the matching base subobject.
        assert(rethrown && typeid(copy) == typeid(std::logic_error));
        assert(!strcmp(copy.what(), "string length"));
    }

    try {
        throw std::bad_exception();
    } catch (const std::exception& error) {
        assert(typeid(error) == typeid(std::bad_exception));
        assert(!strcmp(error.what(), "bad exception"));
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

static void TestResizeStorage() {
    char* text = static_cast<char*>(std::malloc(5));
    assert(text);
    memcpy(text, "snow", 5);
    text = static_cast<char*>(std::realloc(text, 256));
    assert(text && !strcmp(text, "snow"));
    text = static_cast<char*>(std::realloc(text, 3));
    assert(text && !memcmp(text, "sno", 3));
    std::free(text);
}

static void TestSmallBlocks() {
    // VC8 disables the small-block heap by default on recent systems.
    const size_t previous = _get_sbh_threshold();
    assert(_set_sbh_threshold(256) && _get_sbh_threshold() == 256);
    char* buffer = static_cast<char*>(std::calloc(8, 1));
    assert(buffer);
    for (int i = 0; i < 8; ++i)
        assert(buffer[i] == 0);
    memcpy(buffer, "ice", 4);
    buffer = static_cast<char*>(std::realloc(buffer, 80));
    assert(buffer && !strcmp(buffer, "ice"));
    buffer = static_cast<char*>(std::realloc(buffer, 512));
    assert(buffer && !strcmp(buffer, "ice"));
    std::free(buffer);
    assert(_set_sbh_threshold(previous) && _get_sbh_threshold() == previous);
}

struct Label {
    static int live;
    static int fail_at;
    int index;
    std::string text;

    Label() : index(live), text(32, 'x') {
        if (index == fail_at)
            throw std::bad_alloc();
        ++live;
    }

    ~Label() {
        assert(live == index + 1);
        --live;
    }
};

int Label::live;
int Label::fail_at = -1;

static void TestArrayCleanup() {
    Label* labels = new Label[5];
    assert(Label::live == 5);
    delete[] labels;
    assert(Label::live == 0);

    // The fourth constructor throws after allocating its own string.
    Label::fail_at = 3;
    try {
        labels = new Label[5];
        delete[] labels;
        assert(false);
    } catch (const std::bad_alloc&) {
        assert(Label::live == 0);
    }
}

int main() {
    TestBufferMoves();
    TestGrowth(11); // Exactly 15 characters fit in VC8's short string storage.
    TestGrowth(12);
    TestGrowth(96);
    TestExceptionText();
    TestExceptionTypes();
    TestExceptionStorage();
    TestStringBounds();
    TestResizeStorage();
    TestArrayCleanup();
    TestSmallBlocks();
    return 0;
}
