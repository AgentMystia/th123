#include "core/compression.h"

#include <assert.h>
#include <cstring>
#include <vector>

namespace {

void CheckKnownBlock() {
    unsigned char input[] = {'a', 'b', 'c'};
    // The RFC 1950 stream for "abc" at the default compression level.
    unsigned char block[] = {0x78, 0x9c, 0x4b, 0x4c, 0x4a, 0x06, 0, 0x02, 0x4d, 1, 0x27};
    unsigned char encoded[64];
    unsigned char decoded[4] = {};
    assert(CompressBlock(input, sizeof(input), encoded, sizeof(encoded)) == sizeof(block));
    assert(!std::memcmp(block, encoded, sizeof(block)));
    assert(DecompressBlock(block, sizeof(block), decoded, sizeof(decoded)) == sizeof(input));
    assert(!std::memcmp(input, decoded, sizeof(input)) && !decoded[3]);

    // With the last checksum byte missing, inflate returns Z_OK. The game
    // accepts the available output if room remains in the caller's buffer.
    std::memset(decoded, 0, sizeof(decoded));
    assert(DecompressBlock(block, sizeof(block) - 1, decoded, sizeof(decoded)) == sizeof(input));
    assert(!std::memcmp(input, decoded, sizeof(input)) && !decoded[3]);

    // An empty payload still has a zlib header, an empty block and a checksum.
    unsigned int count = CompressBlock(input, 0, encoded, sizeof(encoded));
    assert(count == 8);
    assert(DecompressBlock(encoded, count, decoded, sizeof(decoded)) == 0);
}

void CheckWindowBoundary() {
    // Cross two 32 KiB history windows and leave a partial final block.
    const unsigned int length = 2 * 32768 + 73;
    std::vector<unsigned char> input(length);
    for (unsigned int i = 0; i < length; ++i)
        input[i] = static_cast<unsigned char>(i * 19 + i / 127);
    std::vector<unsigned char> compressed(length + 1024);
    std::vector<unsigned char> decoded(length + 1, 0xff);
    unsigned int size = CompressBlock(&input[0], length, &compressed[0], compressed.size());
    assert(size && size < length);
    assert(DecompressBlock(&compressed[0], size, &decoded[0], length) == length);
    assert(!std::memcmp(&input[0], &decoded[0], length) && decoded[length] == 0xff);
}

} // namespace

int main() {
    CheckKnownBlock();
    CheckWindowBoundary();
    return 0;
}
