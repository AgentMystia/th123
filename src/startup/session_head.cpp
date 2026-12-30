#include <winsock2.h>
#include "network/session.h"

// Keep the shared 24-byte node allocator out of the empty index path.
// The equivalent value-node instantiation is in network/session_nodes.cpp.
#pragma inline_depth(1)
template CNetworkUDP::PeerIndex::_Nodeptr CNetworkUDP::PeerIndex::_Mybase::_Buynode();
