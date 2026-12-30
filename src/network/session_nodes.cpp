#include <winsock2.h>
#include "network/session.h"

// Expand the allocator once in each path. Both still call the shared
// 24-byte node allocator used by the other address index.
#pragma inline_depth(1)
template CNetworkUDP::PeerIndex::_Nodeptr CNetworkUDP::PeerIndex::_Mybase::_Buynode();
template CNetworkUDP::PeerIndex::_Nodeptr CNetworkUDP::PeerIndex::_Mybase::_Buynode(
    CNetworkUDP::PeerIndex::_Nodeptr, CNetworkUDP::PeerIndex::_Nodeptr,
    CNetworkUDP::PeerIndex::_Nodeptr, const CNetworkUDP::PeerIndex::value_type&, char);
