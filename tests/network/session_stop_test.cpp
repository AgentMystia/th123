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

extern "C" int WSAAPI sendto(SOCKET socket, const char* bytes, int count, int flags,
                              const sockaddr* address, int size) {
    assert(session->running && socket == session->socket);
    assert(session->send_lock.section.RecursionCount == 1);
    assert(address == reinterpret_cast<sockaddr*>(&session->remote));
    assert(size == sizeof(session->remote) && !flags);
    assert(count == 1 && bytes[0] == 11);
    Record('N');
    return SOCKET_ERROR;
}

void SessionResources::ClosePeer(unsigned int index) {
    assert(session == this && running && !send_lock.section.RecursionCount);
    assert(index < peers.size() && peers[index].id == int(index));
    Record('0' + index);
}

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
    assert(!session->running && session->status == 1);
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

static void Stop(unsigned int users, unsigned int count, const char* expected) {
    SessionResources current;
    session = &current;
    used = 0;
    current.running = false;
    current.status = 7;
    current.socket = 73;
    current.wake = CreateEventA(0, TRUE, FALSE, 0);
    assert(current.wake);
    current.buffer = count ? new unsigned char[32] : 0;
    g_SocketUsers = users;
    for (unsigned int i = 0; i < count; ++i) {
        SessionPeer peer = {};
        peer.id = i;
        current.peers.push_back(peer);
    }

    current.Stop();
    assert(!used && current.status == 7 && g_SocketUsers == users);
    assert((current.buffer != 0) == (count != 0));
    assert(WaitForSingleObject(current.wake, 0) == WAIT_TIMEOUT);

    current.running = true;
    current.Stop();
    assert(!strcmp(calls, expected));
    assert(!current.running && current.status == 1 && !current.buffer);
    assert(!g_SocketLock.section.RecursionCount);
    unsigned int remaining = users ? users - 1 : 0;
    assert(g_SocketUsers == remaining);
    current.Stop();
    assert(!strcmp(calls, expected) && g_SocketUsers == remaining);
    assert(CloseHandle(current.wake));
}

int main() {
    Stop(2, 2, "N01qsSRCmr");
    Stop(1, 1, "N0qsSRCmrW");
    Stop(0, 0, "NqsSRCmr");
    return 0;
}
