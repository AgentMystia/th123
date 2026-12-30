#include "pattern/program.h"
#include <string.h>

namespace pattern {

void __fastcall StateBuffer::Expand(unsigned size) {
    unsigned capacity = data ? end - data : 1024;
    while (capacity < size) {
        capacity *= 2;
    }
    unsigned used = Size();
    capacity = (capacity + 3) & ~3u;
    char* block = static_cast<char*>(::operator new(capacity));
    memcpy(block, data, used);
    ::operator delete(data);
    data = block;
    position = data + used;
    end = data + capacity;
}

char* __fastcall StateBuffer::Insert(unsigned offset, unsigned size) {
    if (unsigned(end - position) < size) {
        Expand(Size() + size);
    }
    char* result = data + offset;
    memmove(result + size, result, Size() - offset);
    position += size;
    return result;
}

}
