#include <vector>

// CHandleManager stores one generation for each slot. The same vector
// specialization also holds the button counts for connected gamepads.
typedef std::vector<unsigned> Generations;

template void Generations::push_back(const unsigned&);
template Generations::iterator Generations::insert(Generations::iterator, const unsigned&);
template void Generations::_Insert_n(
    Generations::iterator, Generations::size_type, const unsigned&);
