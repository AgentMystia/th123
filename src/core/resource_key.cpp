#include "core/resource_key.h"
#include <cstring>

extern "C" const unsigned long* get_crc_table();

namespace {

inline unsigned int UpdateKey(unsigned int crc, char c, const unsigned long* table) {
    // The engine clears bit 5 on every byte, including punctuation and lead
    // bytes in multibyte names. A locale-aware toupper changes the lookup.
    return (crc >> 8) ^ table[(crc ^ (c & ~0x20)) & 0xff];
}

} // namespace

unsigned int ResourceKey(const char* name, int length) {
    if (!name)
        return 0;

    const unsigned long* table = get_crc_table();
    unsigned int key = ~0u;
    // VC8 unrolls the four pairs in the bulk path. Process the tail singly.
    while (length >= 8) {
        for (int i = 0; i < 4; ++i) {
            key = UpdateKey(key, *name++, table);
            key = UpdateKey(key, *name++, table);
        }
        length -= 8;
    }
    for (; length; --length)
        key = UpdateKey(key, *name++, table);
    return ~key;
}

unsigned int ResourceKey(const char* name) {
    return ResourceKey(name, std::strlen(name));
}
