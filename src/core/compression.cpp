#include "core/compression.h"
#include "core/zlib/zlib.h"
#include "layout.h"

TH123_SIZE(z_stream, 0x38);

// Each call uses an 8-byte aligned stream on the x86 stack. The zlib ABI
// itself still uses 4-byte fields and is shared with the C translation units.

unsigned int CompressBlock(unsigned char* input, unsigned int size, unsigned char* output,
                           unsigned int capacity) {
    __declspec(align(8)) z_stream stream;
    stream.zalloc = Z_NULL;
    stream.zfree = Z_NULL;
    stream.opaque = Z_NULL;
    if (deflateInit(&stream, Z_DEFAULT_COMPRESSION) != Z_OK)
        return 0;

    stream.next_in = input;
    stream.avail_in = size;
    stream.next_out = output;
    stream.avail_out = capacity;
    int status = deflate(&stream, Z_FINISH);
    if (status != Z_STREAM_END && (status != Z_OK || !stream.avail_out))
        return 0;
    if (deflateEnd(&stream) != Z_OK)
        return 0;
    return capacity - stream.avail_out;
}

unsigned int DecompressBlock(unsigned char* input, unsigned int size, unsigned char* output,
                             unsigned int capacity) {
    __declspec(align(8)) z_stream stream;
    stream.zalloc = Z_NULL;
    stream.zfree = Z_NULL;
    stream.opaque = Z_NULL;
    if (inflateInit(&stream) != Z_OK)
        return 0;

    stream.next_in = input;
    stream.avail_in = size;
    stream.next_out = output;
    stream.avail_out = capacity;
    int status = inflate(&stream, Z_NO_FLUSH);
    // The original accepts Z_OK with room left and can return a partial result.
    if (status != Z_STREAM_END && (status != Z_OK || !stream.avail_out))
        return 0;
    if (inflateEnd(&stream) != Z_OK)
        return 0;
    return capacity - stream.avail_out;
}
