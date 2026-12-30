#include <winsock2.h>
#include "network/session.h"
#include "core/critical_section_cleanup.h"

// Both tree destructors inline clear in range erase, but call the recursive
// subtree cleanup and the iterator increment out of line.
typedef CNetworkUDP::PeerIndex PeerIndex;
typedef CNetworkUDP::SecondaryIndex SecondaryIndex;
template __forceinline void PeerIndex::_Mybase::clear();
template __forceinline void SecondaryIndex::_Mybase::clear();
template __declspec(noinline) void PeerIndex::const_iterator::_Inc();
template __declspec(noinline) void SecondaryIndex::const_iterator::_Inc();
template __declspec(noinline) void PeerIndex::_Mybase::_Erase(PeerIndex::_Nodeptr);
template __declspec(noinline) void SecondaryIndex::_Mybase::_Erase(SecondaryIndex::_Nodeptr);

CNetworkUDP::CNetworkUDP() {
    listener = 0;
    buffer = 0;
    buffer_size = 0;
}

CNetworkUDP::~CNetworkUDP() {
    if (buffer) {
        delete[] buffer;
        buffer = 0;
    }
}
