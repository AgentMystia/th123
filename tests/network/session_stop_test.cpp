// Link local Winsock entry points. This test never creates or uses a socket.
#define WINSOCK_API_LINKAGE
#include <winsock2.h>
#include "network/session.h"

#include <assert.h>
#include <string.h>

CCriticalSection g_SocketLock;

static SessionResources* session;
static char calls[32];
static int used;

static void Record(char tag) {
    assert(used < sizeof(calls) - 1);
    calls[used++] = tag;
    calls[used] = 0;
}

static bool fail_startup;
static unsigned attempts;
static bool received;
static bool native_workers;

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
    assert(port == 12000);
    return 0xe02e;
}

extern "C" int WSAAPI bind(SOCKET socket, const sockaddr* address, int length) {
    assert(socket == 73 && address == reinterpret_cast<sockaddr*>(&session->local));
    assert(length == sizeof(sockaddr_in) && session->local.sin_family == AF_INET);
    assert(session->local.sin_port == 0xe02e && session->local.sin_addr.s_addr == INADDR_ANY);
    Record('B');
    return 0;
}

// Keep the actual two sending workers. No receive worker should access a network.
DWORD WINAPI ReceivePackets(void* owner) {
    assert(owner == session);
    received = true;
    return 0;
}

static bool Indexed(SessionPeer& peer) {
    typedef SessionResources::PeerIndex Peers;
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
            SessionPeer& peer = session->peers[i];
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
        assert(index < session->peers.size() && session->peers[index].id == -1);
        assert(session->peers[index].state == 10);
        assert(!Indexed(session->peers[index]));
        assert(session->peer_count == session->by_address.size() + 1);
        Record('0' + index);
    }
};

extern "C" int WSAAPI shutdown(SOCKET socket, int how) {
    assert(!session->running && socket == session->socket);
    assert(how == SD_SEND || how == SD_RECEIVE);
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

WorkerThread::WorkerThread() : handle(0), id(0) {}
WorkerThread::~WorkerThread() { assert(!handle); }

void WorkerThread::Join() {
    assert(session->status == 1);
    if (session->running) {
        assert(!handle);
        Record(this == &session->monitor ? 'M' : this == &session->receiver ? 'R' : 'T');
        return;
    }
    if (handle) {
        assert(WaitForSingleObject(handle, 5000) == WAIT_OBJECT_0);
        assert(CloseHandle(handle));
        handle = 0;
    }
    if (!native_workers)
        assert(WaitForSingleObject(session->wake, 0) == WAIT_OBJECT_0);
    if (this == &session->request)
        Record('q');
    else if (this == &session->sender)
        Record('s');
    else if (this == &session->monitor)
        Record('m');
    else {
        assert(this == &session->receiver);
        Record('r');
    }
}

static void AddPeers(SessionResources& current, unsigned int count) {
    // Open initializes all sixteen slots before consulting Winsock. Use that
    // path to exercise the same private LTCG allocation helpers as the game.
    if (count) {
        current.running = false;
        g_SocketUsers = 0;
        fail_startup = true;
        assert(!current.Open(LinkedVersion(), 12000));
        assert(current.peers.size() == 16 && !g_SocketUsers && !current.running);
        assert(count <= current.peers.size());
        used = 0;
    }
    current.peer_count = count;
    for (unsigned int i = 0; i < count; ++i) {
        SessionPeer& peer = current.peers[i];
        peer.id = i;
        peer.state = 0;
        peer.address.sin_addr.s_addr = 17;
        peer.address.sin_port = static_cast<unsigned short>(20 + i);
        current.by_address.insert(std::make_pair(peer.address.sin_addr.s_addr, &peer));
    }
}

#include "session_queue_checks.h"

static void CheckPeerIndex() {
    SessionResources current;
    session = &current;
    used = 0;
    AddPeers(current, 3);
    current.running = true;
    current.socket = 98;
    current.SetListener(0);
    current.peers[1].state = 10;
    assert(!current.PeerExpired(1));
    current.peers[1].state = 11;
    assert(current.PeerExpired(1));
    current.peers[1].state = 0;
    assert(!current.PeerExpired(1));
    current.ClosePeer(1);
    current.ClosePeer(1);
    assert(!strcmp(calls, "b"));
    assert(current.peer_count == 2 && current.by_address.size() == 2);
    assert(current.peers[1].id == -1 && current.peers[1].state == 10);
    assert(current.PeerExpired(1));
    assert(Indexed(current.peers[0]) && !Indexed(current.peers[1]) && Indexed(current.peers[2]));
    assert(!current.listener_lock.section.RecursionCount);
    assert(!current.peer_lock.section.RecursionCount);
}

static void Stop(unsigned int users, unsigned int count, const char* expected) {
    SessionResources current;
    session = &current;
    used = 0;
    AddPeers(current, count);
    current.running = false;
    current.status = 7;
    current.socket = 73;
    current.wake = CreateEventA(0, TRUE, FALSE, 0);
    assert(current.wake);
    current.buffer = count ? new unsigned char[32] : 0;
    g_SocketUsers = users;
    Listener listener;
    current.SetListener(&listener);
    assert(current.listener == &listener);

    current.Stop();
    assert(!used && current.status == 7 && g_SocketUsers == users);
    assert((current.buffer != 0) == (count != 0));
    assert(WaitForSingleObject(current.wake, 0) == WAIT_TIMEOUT);

    current.running = true;
    current.Stop();
    assert(!strcmp(calls, expected));
    assert(!current.running && current.status == 1 && !current.buffer);
    assert(!current.peer_count && current.by_address.empty());
    assert(!current.listener_lock.section.RecursionCount);
    assert(!current.peer_lock.section.RecursionCount);
    assert(!g_SocketLock.section.RecursionCount);
    unsigned int remaining = users ? users - 1 : 0;
    assert(g_SocketUsers == remaining);
    current.Stop();
    assert(!strcmp(calls, expected) && g_SocketUsers == remaining);
    assert(CloseHandle(current.wake));
}

static void CheckOpen() {
    SessionResources current;
    session = &current;
    used = 0;
    current.running = false;
    current.wake = 0;
    native_workers = true;
    current.buffer = new unsigned char[12];
    current.listener = 0;
    current.peer_count = 9;
    SessionVersion version = LinkedVersion();
    fail_startup = true;
    attempts = 0;
    assert(!current.Open(version, 12000));
    assert(!strcmp(calls, "AA") && !g_SocketUsers && current.buffer && !current.running);
    assert(!g_SocketLock.section.RecursionCount && current.status == 1);
    assert(!current.peer_count && current.peers.size() == 16 && current.peer_limit == 16);
    for (unsigned i = 0; i < current.peers.size(); ++i)
        assert(current.peers[i].id == -1);
    assert(!memcmp(&current.version, &version, sizeof(version)));
    assert(!memcmp(&current.alternate, &version, sizeof(version)));

    current.peers[5].id = 5;
    current.packets.push_back(ResourceHandle());
    version = StandaloneVersion();
    fail_startup = false;
    attempts = 0;
    assert(current.Open(version, 12000));
    assert(!strcmp(calls, "AAAADBMRT") && current.running && g_SocketUsers == 1);
    assert(current.packets.empty() && !current.buffer && current.peers[5].id == -1);
    assert(!memcmp(&current.version, &version, sizeof(version)));
    assert(!memcmp(&current.alternate, &version, sizeof(version)));
    // Do not race Stop against publication of the auto-reset wake event.
    WaitForWake(current);
    current.Stop();
    assert(!strcmp(calls, "AAAADBMRTNqsSRCmrW"));
    assert(!current.running && !g_SocketUsers && received);
    assert(!current.wake);
    native_workers = false;
}

int main() {
    CheckOpen();
    SessionVersion linked = LinkedVersion();
    SessionVersion standalone = StandaloneVersion();
    assert(linked.words[0] == 0xd965736e && linked.words[3] == 0x95723431);
    assert(standalone.words[0] == 0xc867c946 && standalone.words[3] == 0x4a40d5d4);
    CheckPeerIndex();
    CheckQueue();
    CheckHeartbeat();
    Stop(2, 2, "Na0b1qsSRCmr");
    Stop(1, 1, "Na0qsSRCmrW");
    Stop(0, 0, "NqsSRCmr");
    return 0;
}
