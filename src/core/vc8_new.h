#pragma once

// Include this first in units where VC8's per-file bad_alloc message pointer
// must occupy a separate section from the initialized game objects.
#pragma data_seg(push, ".data$alloc")
#include <new>
#pragma data_seg(pop)
