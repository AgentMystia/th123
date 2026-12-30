#include <xmemory>

// The vector growth path calls this two-argument helper directly.
template unsigned* std::_Allocate(size_t, unsigned*);
