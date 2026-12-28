#include "texture/bitmap.h"

#include <cassert>
#include <cstring>

// The registered methods operate on memory. File readers are separate virtual
// entry points and should never be called by the copy path.
bool CBitmapData::Load(const char*) { assert(false); return false; }
bool CBitmapData::LoadPng(const char*) { assert(false); return false; }
bool CBitmapData::LoadConverted(const char*) { assert(false); return false; }

static void CheckCopy(unsigned char depth, unsigned int size, unsigned int bytes) {
    unsigned char source[48];
    for (unsigned int i = 0; i < sizeof(source); ++i) {
        source[i] = static_cast<unsigned char>(i * 3);
    }
    BitmapView view = { 2, 3, 4, depth, size, source };
    CBitmapData image;
    assert(!image.depth && !image.pixels && !image.palette && !image.size);
    image.Assign(view);
    assert(image.width == 2 && image.height == 3 && image.stride == 4);
    assert(image.depth == depth && image.size == size);
    assert(!image.palette && image.pixels != source);
    assert(!std::memcmp(image.pixels, source, bytes));
    source[bytes - 1] = 0;
    assert(image.pixels[bytes - 1] == (bytes - 1) * 3);
}

int main() {
    CheckCopy(8, 0, 12);
    CheckCopy(16, 0, 24);
    CheckCopy(24, 0, 48);
    CheckCopy(32, 0, 48);
    CheckCopy(8, 4, 4);
    CheckCopy(32, 8, 8);
}
