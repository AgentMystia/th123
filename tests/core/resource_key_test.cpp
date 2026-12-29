#include "core/resource_key.h"

#include <assert.h>
#include <string.h>

// Independent, bit-at-a-time CRC for the name bytes after case folding.
static unsigned int Expected(const char* name, int length) {
    unsigned int crc = 0xffffffffu;
    for (int i = 0; i < length; ++i) {
        crc ^= static_cast<unsigned char>(name[i]) & 0xdf;
        for (int bit = 0; bit < 8; ++bit) {
            bool carry = (crc & 1) != 0;
            crc >>= 1;
            if (carry)
                crc ^= 0xedb88320u;
        }
    }
    return ~crc;
}

int main() {
    assert(ResourceKey(0, 20) == 0 && ResourceKey("", 0) == 0);
    assert(ResourceKey("abcdefg", 7) == 0x0e6f94bcu);
    assert(ResourceKey("abcdefgh", 8) == 0x68dcb61cu);
    assert(ResourceKey("abcdefghi", 9) == 0xc96b9640u);
    const char name[] = "data/test/SAMPLE.bin";
    assert(ResourceKey(name, strlen(name)) == 0x3d8ce76au);
    assert(ResourceKey(name) == 0x3d8ce76au && ResourceKey("") == 0);
    assert(ResourceKey("abcdefg\0ignored") == ResourceKey("abcdefg", 7));
    assert(ResourceKey(name, strlen(name)) == ResourceKey("DATA/TEST/sample.BIN", 20));
    // The comparison also folds punctuation, control bytes and non-ASCII bytes.
    assert(ResourceKey("/", 1) == ResourceKey("\x0f", 1));
    assert(ResourceKey("\x81\xa1\xcd\0x", 5) == 0xe38663b4u);

    char bytes[256];
    for (int i = 0; i < 256; ++i)
        bytes[i] = static_cast<char>(i);
    for (int n = 0; n <= 256; ++n)
        assert(ResourceKey(bytes, n) == Expected(bytes, n));
    return 0;
}
