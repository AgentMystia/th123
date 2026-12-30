#include <winsock2.h>
#include "network/session.h"

// Keep the shared 24-byte node allocator out of both empty index paths.
// The equivalent value-node instantiation is in network/session_nodes.cpp.
#pragma inline_depth(1)
template CNetworkUDP::PeerIndex::_Nodeptr CNetworkUDP::PeerIndex::_Mybase::_Buynode();
template CNetworkUDP::SecondaryIndex::_Nodeptr CNetworkUDP::SecondaryIndex::_Mybase::_Buynode();
