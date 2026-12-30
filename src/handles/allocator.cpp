#include <xmemory>

// VC8 expands the allocator call once in vector::_Insert_n and keeps
// the separate 86-byte allocator::allocate for other containers.
// This file has only one specialization. VC8 instantiates it at end of
// file, so restoring the inline depth here would change its body.
#pragma inline_depth(1)
template __forceinline unsigned* std::allocator<unsigned>::allocate(size_t);
