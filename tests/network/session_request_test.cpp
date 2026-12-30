// Run the actual request worker. Every address and socket operation is local
// to the fixture, including name lookup and the temporary port.
#define WINSOCK_API_LINKAGE
#include <winsock2.h>
#include "network/session_message.h"

#include <assert.h>
#include <string.h>

CCriticalSection g_SocketLock;

static SessionResources* session;
static SessionRequest player;
static unsigned int sent;
static unsigned int joined;
static unsigned int closed;
static unsigned int lookups;
static unsigned short local_port;
static bool unavailable;
static bool reject_bind;
static bool timeout;

extern "C" unsigned short WSAAPI htons(unsigned short port) {
    return static_cast<unsigned short>((port >> 8) | (port << 8));
}

extern "C" unsigned short WSAAPI ntohs(unsigned short port) {
    return htons(port);
}

extern "C" unsigned long WSAAPI htonl(unsigned long value) {
    assert(value == INADDR_ANY);
    return value;
}

extern "C" unsigned long WSAAPI inet_addr(const char* name) {
    if (!strcmp(name, "192.0.2.1"))
        return 0x010200c0;
    return INADDR_NONE;
}

extern "C" hostent* WSAAPI gethostbyname(const char* name) {
    ++lookups;
    assert(session->send_lock.section.RecursionCount);
    if (!strcmp(name, "missing"))
        return 0;
    static hostent host;
    static char* entries[2];
    static unsigned long address = 0x020200c0;
    entries[0] = !strcmp(name, "empty") ? 0 : reinterpret_cast<char*>(&address);
    host.h_addr_list = entries;
    return &host;
}

extern "C" SOCKET WSAAPI socket(int family, int type, int protocol) {
    assert(family == AF_INET && type == SOCK_DGRAM && !protocol);
    return unavailable ? INVALID_SOCKET : 31;
}

extern "C" int WSAAPI bind(SOCKET socket, const sockaddr* address, int size) {
    assert(socket == 31 && size == sizeof(sockaddr_in));
    const sockaddr_in& local = *reinterpret_cast<const sockaddr_in*>(address);
    assert(local.sin_family == AF_INET && local.sin_addr.s_addr == INADDR_ANY);
    local_port = ntohs(local.sin_port);
    assert(local_port >= 11000 && local_port < 12000);
    return reject_bind ? SOCKET_ERROR : 0;
}

extern "C" int WSAAPI closesocket(SOCKET socket) {
    assert(socket == 31);
    ++closed;
    return 0;
}

extern "C" int WSAAPI sendto(SOCKET socket, const char* data, int size, int flags,
                              const sockaddr* dest, int address_size) {
    assert(!flags && address_size == sizeof(sockaddr_in));
    assert(session->send_lock.section.RecursionCount == 1);
    assert(!memcmp(dest, &session->requested, address_size));
    const SessionMessage& msg = *reinterpret_cast<const SessionMessage*>(data);
    if (msg.kind == 1) {
        assert(size == 37 && session->status == 2);
        assert(!memcmp(&msg.greeting.local, dest, address_size));
        assert(!memcmp(&msg.greeting.destination, dest, address_size));
        const unsigned int per_round = unavailable || reject_bind ? 3 : 5;
        const unsigned int index = sent % per_round;
        const unsigned int round = sent / per_round;
        const unsigned short port = msg.greeting.port;
        assert(socket == (per_round == 5 && index == 1 ? 31u : session->socket));
        if (!index || (per_round == 5 && index == 1)) {
            assert(!port);
        } else if (index == (per_round == 5 ? 2u : 1u)) {
            assert(port == round);
        } else if (index == (per_round == 5 ? 3u : 2u)) {
            assert(port == session->unknown_024 + round);
        } else {
            assert(port == local_port + round);
        }
        if (++sent == per_round && !timeout)
            session->status = 3;
    } else {
        assert(msg.kind == 5 && session->status == 3 && socket == session->socket);
        assert(size == 25 + session->buffer_size && msg.join.size == session->buffer_size);
        assert(!memcmp(&msg.join.version, &session->version, sizeof session->version));
        assert(msg.join.port == session->unknown_024 && msg.join.slots == session->peer_limit);
        if (msg.join.size) {
            assert(msg.join.size == sizeof player);
            assert(!memcmp(&msg.join.request, &player, sizeof player));
        }
        ++joined;
        session->status = 4;
    }
    return size;
}

// The other workers and the shared startup and shutdown paths stay idle.
extern "C" int WSAAPI recvfrom(SOCKET, char*, int, int, sockaddr*, int*) { assert(false); return -1; }
extern "C" int WSAAPI shutdown(SOCKET, int) { assert(false); return -1; }
extern "C" int WSAAPI WSACleanup() { assert(false); return -1; }
extern "C" int WSAAPI WSAStartup(WORD, WSADATA*) { assert(false); return -1; }
extern "C" int WSAAPI WSAGetLastError() { assert(false); return 0; }

static void Finish(unsigned int greetings, unsigned int joins, unsigned int closes) {
    assert(WaitForSingleObject(session->request.handle, 20000) == WAIT_OBJECT_0);
    assert(!session->request.IsRunning());
    session->request.Join();
    assert(sent == greetings && joined == joins && closed == closes);
    assert(session->status == (timeout ? 6 : 4));
    assert(!session->send_lock.section.RecursionCount);
    assert(session->targets.size() == 1);
    assert(!memcmp(&session->target, &session->requested, sizeof session->requested));
    assert(!memcmp(&session->previous_target, &session->requested, sizeof session->requested));
    sent = joined = closed = 0;
}

int main() {
    SessionResources current;
    session = &current;
    current.socket = 30;
    current.running = true;
    current.buffer = 0;
    current.buffer_size = 0;
    current.version = LinkedVersion();
    current.unknown_024 = 10800;
    current.peer_limit = 4;
    memset(&current.requested, 0, sizeof current.requested);
    player.playing = true;
    player.name_length = 4;
    memcpy(player.name, "blue", 5);

    for (int status = 2; status <= 3; ++status) {
        current.status = status;
        assert(!current.Request("busy", 1, &player, sizeof player));
        assert(!current.buffer && !current.request.handle && !lookups);
    }
    current.status = 1;
    assert(!current.Request("missing", 1, &player, sizeof player));
    assert(current.buffer_size == sizeof player && !memcmp(current.buffer, &player, sizeof player));
    assert(!current.Request("empty", 2, 0, 0));
    assert(!current.buffer && !current.buffer_size && !current.request.handle && lookups == 2);

    // Hold the worker at its first send until the active-thread check runs.
    EnterCriticalSection(&current.send_lock.section);
    assert(current.Request("fixture", 10800, &player, sizeof player));
    assert(current.request.handle && current.request.IsRunning());
    assert(!current.Request("busy", 1, 0, 0));
    LeaveCriticalSection(&current.send_lock.section);
    Finish(5, 1, 1);
    assert(current.requested.sin_addr.s_addr == 0x020200c0 && lookups == 3);

    unsigned char* saved = current.buffer;
    reject_bind = true;
    assert(current.Request(0, 0, 0, 0xffff));
    Finish(3, 1, 1);
    assert(current.buffer == saved && current.requested.sin_port == htons(10800));
    reject_bind = false;
    unavailable = true;
    assert(current.Request("192.0.2.1", 10801, 0, 0));
    Finish(3, 1, 0);
    assert(!current.buffer && !current.buffer_size && lookups == 3);
    assert(current.requested.sin_addr.s_addr == 0x010200c0);

    timeout = true;
    assert(current.Request(0, 0, 0, 0xffff));
    Finish(34 * 3, 0, 0);
    assert(current.target_index == 1);
    return 0;
}
