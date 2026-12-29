#pragma once

// The game makes one zlib call per block, using a separate output buffer.
// Only pass trusted game data with a known sufficient capacity. Zero can
// mean either failure or an empty result.
unsigned int CompressBlock(unsigned char* input, unsigned int size, unsigned char* output,
                           unsigned int capacity);
unsigned int DecompressBlock(unsigned char* input, unsigned int size, unsigned char* output,
                             unsigned int capacity);
