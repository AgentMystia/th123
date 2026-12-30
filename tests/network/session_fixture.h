#pragma once

// Link local Winsock entry points. This test never creates or uses a socket.
#include <winsock2.h>
#include "network/session_message.h"

#include <assert.h>
#include <string.h>

static CNetworkUDP* session;
static char calls[32];
static int used;

static void Record(char tag) {
    assert(used < sizeof(calls) - 1);
    calls[used++] = tag;
    calls[used] = 0;
}

static bool fail_startup;
static unsigned attempts;
static HANDLE receiver_ready;
static HANDLE receiver_done;
static bool native_workers;

static bool CaptureReply(const char* data, int count, const sockaddr* address);
static bool CheckDatagram(const char* data, int count, const sockaddr* address);

extern "C" int WSAAPI WSAStartup(WORD version, WSADATA* output) {
    assert(g_SocketLock.section.RecursionCount == 1 && !g_SocketUsers);
    assert(version == MAKEWORD(2, 0) && output);
    Record('A');
    ++attempts;
    // The second result decides success. Use an unlisted error to avoid a dialog.
    return fail_startup || attempts == 1 ? WSAEINVAL : 0;
}

extern "C" int WSAAPI WSAGetLastError() {
    assert(false);
    return 0;
}

extern "C" SOCKET WSAAPI socket(int family, int type, int protocol) {
    assert(family == AF_INET && type == SOCK_DGRAM && !protocol);
    assert(g_SocketUsers == 1 && !g_SocketLock.section.RecursionCount);
    Record('D');
    return 73;
}

extern "C" unsigned short WSAAPI htons(unsigned short port) {
    return static_cast<unsigned short>(port << 8 | port >> 8);
}

extern "C" int WSAAPI bind(SOCKET socket, const sockaddr* address, int length) {
    assert(socket == 73 && address == reinterpret_cast<sockaddr*>(&session->local));
    assert(length == sizeof(sockaddr_in) && session->local.sin_family == AF_INET);
    assert(session->local.sin_port == 0xe02e && session->local.sin_addr.s_addr == INADDR_ANY);
    Record('B');
    return 0;
}

extern "C" unsigned short WSAAPI ntohs(unsigned short port) {
    return htons(port);
}

// These receive scenarios never start the separate outgoing request worker.
extern "C" unsigned long WSAAPI htonl(unsigned long) {
    assert(false);
    return 0;
}

extern "C" unsigned long WSAAPI inet_addr(const char*) {
    assert(false);
    return INADDR_NONE;
}

extern "C" hostent* WSAAPI gethostbyname(const char*) {
    assert(false);
    return 0;
}

// vector::operator[] and forward tree increments use private register
// conventions inside the game object. Walk the same storage through the
// ordinary driver's contiguous storage and inline forward iteration.
static SessionPeer& Slot(unsigned int index) {
    assert(index < session->peers.size());
    return (&session->peers.front())[index];
}

template __forceinline void CNetworkUDP::PeerIndex::const_iterator::_Inc();
template __forceinline CNetworkUDP::PeerIndex::const_iterator&
    CNetworkUDP::PeerIndex::const_iterator::operator++();

static bool Indexed(SessionPeer& peer) {
    typedef CNetworkUDP::PeerIndex Peers;
    const Peers& entries = session->by_address;
    for (Peers::const_iterator it = entries.begin(); it != entries.end(); ++it) {
        if (it->second == &peer)
            return true;
    }
    return false;
}

extern "C" int WSAAPI sendto(SOCKET socket, const char* bytes, int count, int flags,
                              const sockaddr* address, int size) {
    assert(session->running && socket == session->socket);
    assert(size == sizeof(session->remote) && !flags);
    if (CaptureReply(bytes, count, address))
        return count;
    if (CheckDatagram(bytes, count, address))
        return SOCKET_ERROR;
    assert(count == 1 && bytes[0] == 11);
    if (address == reinterpret_cast<sockaddr*>(&session->remote)) {
        assert(session->send_lock.section.RecursionCount == 1);
        assert(!session->peer_lock.section.RecursionCount);
        Record('N');
    } else {
        assert(!session->send_lock.section.RecursionCount);
        assert(session->peer_lock.section.RecursionCount == 1);
        for (unsigned int i = 0; i < session->peers.size(); ++i) {
            SessionPeer& peer = Slot(i);
            if (address == reinterpret_cast<sockaddr*>(&peer.address)) {
                assert(peer.id == int(i));
                assert(Indexed(peer));
                Record('a' + i);
                return SOCKET_ERROR;
            }
        }
        assert(false);
    }
    return SOCKET_ERROR;
}

class Listener : public INetworkUDPEventProc {
public:
    virtual void Accepted(int, const SessionIdentity*, unsigned int) { assert(false); }
    virtual void Rejected(int) { assert(false); }
    virtual void Receive(const unsigned char*, unsigned int) { assert(false); }
    virtual void PeerMessage(unsigned int, const unsigned char*, unsigned int) { assert(false); }
    virtual int Admission(unsigned int, int*, const SessionRequest*, unsigned int,
                          const SessionIdentity**, unsigned short*) { assert(false); return 0; }
    virtual void PeerClosed(unsigned int index) {
        assert(session->running && !session->send_lock.section.RecursionCount);
        assert(session->peer_lock.section.RecursionCount == 1);
        assert(session->listener_lock.section.RecursionCount == 1);
        assert(index < session->peers.size() && Slot(index).id == -1);
        assert(Slot(index).state == 10);
        assert(!Indexed(Slot(index)));
        assert(session->peer_count == session->by_address.size() + 1);
        Record('0' + index);
    }
};

extern "C" int WSAAPI shutdown(SOCKET socket, int how) {
    assert(!session->running && socket == session->socket);
    assert(how == SD_SEND || how == SD_RECEIVE);
    if (native_workers && how == SD_RECEIVE)
        assert(SetEvent(receiver_done));
    Record(how == SD_SEND ? 'S' : 'R');
    return SOCKET_ERROR;
}

extern "C" int WSAAPI closesocket(SOCKET socket) {
    assert(socket == session->socket);
    Record('C');
    return 0;
}

extern "C" int WSAAPI WSACleanup() {
    assert(g_SocketLock.section.RecursionCount == 1 && !g_SocketUsers);
    Record('W');
    return 0;
}

static void AddPeers(CNetworkUDP& current, unsigned int count);

#include "session_queue_checks.h"
#include "session_receive_checks.h"

static void CheckPeerIndex() {
    CNetworkUDP current;
    session = &current;
    used = 0;
    AddPeers(current, 3);
    current.running = true;
    current.socket = 98;
    current.SetListener(0);
    Slot(1).state = 10;
    assert(!current.PeerExpired(1));
    Slot(1).state = 11;
    assert(current.PeerExpired(1));
    Slot(1).state = 0;
    assert(!current.PeerExpired(1));
    current.ClosePeer(1);
    current.ClosePeer(1);
    assert(!strcmp(calls, "b"));
    assert(current.peer_count == 2 && current.by_address.size() == 2);
    assert(Slot(1).id == -1 && Slot(1).state == 10);
    assert(current.PeerExpired(1));
    assert(Indexed(Slot(0)) && !Indexed(Slot(1)) && Indexed(Slot(2)));
    assert(!current.listener_lock.section.RecursionCount);
    assert(!current.peer_lock.section.RecursionCount);
}
