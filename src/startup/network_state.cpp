#include <winsock2.h>
#include "network/session.h"
#include "core/critical_section.h"

CCriticalSection g_SocketLock;

// Instantiate the three pointer copies at normal inline depth before
// the sentinel allocation in session_head.cpp.
template void std::allocator<CNetworkUDP::PeerIndex::_Nodeptr>::construct(
    CNetworkUDP::PeerIndex::_Nodeptr*, const CNetworkUDP::PeerIndex::_Nodeptr&);
