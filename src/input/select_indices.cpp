#include <vector>

// CSelect grows signed stage and slot lists in select_setup.cpp. Emit their
// shared vector operations under LTCG while the scene constructor stays /O2.
template __declspec(noinline) int* std::_Allocate(size_t, int*);
template void std::vector<int>::push_back(const int&);
