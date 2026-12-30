// Construct the socket lock last, after the timer in the same startup group.
#pragma init_seg(".CRT$XCX")

#include <winsock2.h>
#include "network/session.h"
#include "core/critical_section.h"

CCriticalSection g_SocketLock;

// Instantiate the node pointer copies for both trees at normal inline
// depth before instantiating their sentinels in session_head.cpp.
template void std::allocator<CNetworkUDP::PeerIndex::_Nodeptr>::construct(
    CNetworkUDP::PeerIndex::_Nodeptr*, const CNetworkUDP::PeerIndex::_Nodeptr&);
template void std::allocator<CNetworkUDP::SecondaryIndex::_Nodeptr>::construct(
    CNetworkUDP::SecondaryIndex::_Nodeptr*, const CNetworkUDP::SecondaryIndex::_Nodeptr&);
