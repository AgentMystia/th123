#pragma once

#include <stddef.h>

// Check the x86 layout where an object crosses a module boundary.
#define TH123_SIZE(type, bytes) typedef char size_of_##type[(sizeof(type) == (bytes)) ? 1 : -1]
#define TH123_OFFSET(type, field, bytes) \
    typedef char offset_of_##type##_##field[(offsetof(type, field) == (bytes)) ? 1 : -1]
