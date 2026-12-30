#include <winsock2.h>
#include "network/session.h"
#include "core/pool_lock.h"

// The sentinel and value nodes both construct three links. Instantiate the
// pointer copy at normal inline depth before the node allocation helpers.
template void std::allocator<CNetworkUDP::PeerIndex::_Nodeptr>::construct(
    CNetworkUDP::PeerIndex::_Nodeptr*, const CNetworkUDP::PeerIndex::_Nodeptr&);

// The private increment and dereference paths are shared by the receive
// loop. Keep this at the first instantiation of the address index.
template __declspec(noinline) void CNetworkUDP::PeerIndex::const_iterator::_Inc();

template __declspec(noinline) CNetworkUDP::PeerIndex::value_type*
    CNetworkUDP::PeerIndex::iterator::operator->() const;

// Inserting a new address calls the tree helper with its original stack arguments.
template __declspec(noinline) void CNetworkUDP::PeerIndex::_Mybase::_Rrotate(
    CNetworkUDP::PeerIndex::_Nodeptr);

unsigned int g_SocketUsers;

const char kClose = 11;

void CNetworkUDP::NotifyClose() {
    __declspec(align(8)) NET_PACKET_UDP_BUFFER packet;
    packet.data[0] = kClose;
    EnterCriticalSection(&send_lock.section);
    sendto(socket, packet.data, 1, 0, reinterpret_cast<sockaddr*>(&remote), sizeof(remote));
    LeaveCriticalSection(&send_lock.section);
    for (unsigned int i = 0; i < peers.size(); ++i) {
        ClosePeer(i);
    }
    status = 1;
}

void ReleaseSockets() {
    EnterCriticalSection(&g_SocketLock.section);
    if (g_SocketUsers > 0 && --g_SocketUsers == 0)
        WSACleanup();
    LeaveCriticalSection(&g_SocketLock.section);
}

void CNetworkUDP::Stop() {
    if (!running)
        return;
    NotifyClose();
    running = false;
    SetEvent(wake);
    request.Join();
    sender.Join();
    shutdown(socket, SD_SEND);
    shutdown(socket, SD_RECEIVE);
    closesocket(socket);
    monitor.Join();
    receiver.Join();
    ReleaseSockets();
    if (buffer) {
        delete[] buffer;
        buffer = 0;
    }
}

void CNetworkUDP::SetListener(INetworkUDPEventProc* value) {
    NativeSectionGuard guard(listener_lock);
    listener = value;
}

CNetworkUDP::PeerIndex::iterator CNetworkUDP::FindPeer(const sockaddr_in& address) {
    std::pair<PeerIndex::iterator, PeerIndex::iterator> range =
        by_address.equal_range(address.sin_addr.s_addr);
    for (PeerIndex::iterator it = range.first; it != range.second; ++it) {
        if ((*it).second->address.sin_port == address.sin_port)
            return it;
    }
    return by_address.end();
}

void CNetworkUDP::ClosePeer(unsigned int index) {
    NativeSectionGuard guard(peer_lock);
    if (peers[index].id != -1) {
        __declspec(align(8)) NET_PACKET_UDP_BUFFER packet;
        packet.data[0] = kClose;
        sendto(socket, packet.data, 1, 0,
               reinterpret_cast<sockaddr*>(&peers[index].address), sizeof(sockaddr_in));
        by_address.erase(FindPeer(peers[index].address));
        peers[index].state = 10;
        peers[index].id = -1;
        NativeSectionGuard callbacks(listener_lock);
        if (listener)
            listener->PeerClosed(index);
        --peer_count;
    }
}

bool CNetworkUDP::PeerExpired(unsigned int index) {
    NativeSectionGuard guard(peer_lock);
    if (peers[index].id == -1)
        return true;
    return peers[index].state > 10;
}
