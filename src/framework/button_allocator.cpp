#include <xmemory>

// The button-count vector calls _Allocate directly in _Insert_n. A single
// inline level also preserves the 86-byte allocator::allocate at 00406080.
// Keep this translation unit limited to that specialization. VC8 instantiates
// it at end of file, so resetting the depth here would affect its body.
#pragma inline_depth(1)
template __forceinline unsigned* std::allocator<unsigned>::allocate(size_t);
