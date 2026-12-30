#define WINSOCK_API_LINKAGE
#include <winsock2.h>
#include "network/session_message.h"
#include "core/pool_lock.h"

template __declspec(noinline) void std::vector<sockaddr_in>::push_back(const sockaddr_in&);

// The scene loader calls IsRunning out of line. The session polls the same
// native handle inline before taking its send lock.
static __forceinline bool WorkerActive(const WorkerThread& worker) {
    if (worker.handle) {
        DWORD code;
        GetExitCodeThread(worker.handle, &code);
        return code == STILL_ACTIVE;
    }
    return false;
}

struct RequestParameters {
    SessionResources* session;
    unsigned short size;
    unsigned char* data;
    int claimed;
};

static DWORD WINAPI SendRequest(void* data);

bool SessionResources::Request(const char* address, unsigned short port,
                               const SessionRequest* payload, unsigned short size) {
    if (WorkerActive(request))
        return false;
    NativeSectionGuard guard(send_lock);
    if (status == 2 || status == 3)
        return false;
    // A retry passes 0xffff to reuse the previous payload, even if empty.
    if (size < 0xffff) {
        if (buffer)
            delete[] buffer;
        buffer_size = size;
        if (size) {
            buffer = new unsigned char[size];
            memcpy(buffer, payload, buffer_size);
        } else {
            buffer = 0;
        }
    }

    // The caller keeps this frame and the payload alive until the worker
    // has copied them. A retry can also reuse the saved destination.
    RequestParameters job;
    job.claimed = 0;
    job.session = this;
    job.data = buffer;
    job.size = buffer_size;
    if (address) {
        requested.sin_family = AF_INET;
        requested.sin_port = htons(port);
        requested.sin_addr.s_addr = inet_addr(address);
        if (requested.sin_addr.s_addr == INADDR_NONE) {
            hostent* host = gethostbyname(address);
            if (!host)
                return false;
            char* const* hosts = host->h_addr_list;
            if (!hosts[0])
                return false;
            requested.sin_addr = *reinterpret_cast<const in_addr*>(hosts[0]);
        }
    }

    target = requested;
    previous_target = requested;
    targets.clear();
    targets.push_back(requested);
    status = 2;
    request.Start(SendRequest, &job);
    while (!job.claimed)
        WaitForSingleObject(request.handle, 16);
    return true;
}

static __forceinline void SendGreeting(SOCKET socket, const NET_PACKET_UDP_BUFFER& packet,
                                       const sockaddr_in& target) {
    sendto(socket, packet.data, 1 + sizeof(SessionGreeting), 0,
           reinterpret_cast<const sockaddr*>(&target), sizeof target);
}

static DWORD WINAPI SendRequest(void* data) {
    RequestParameters& job = *static_cast<RequestParameters*>(data);
    SessionResources& session = *job.session;
    HANDLE thread = session.request.handle;
    NET_PACKET_UDP_BUFFER greeting;
    NET_PACKET_UDP_BUFFER joining;
    SessionMessage& hello = Message(greeting);
    SessionMessage& packet = Message(joining);
    hello.kind = 1;
    packet.kind = 5;
    packet.join.version = session.version;
    packet.join.port = session.unknown_024;
    packet.join.slots = static_cast<unsigned char>(session.peer_limit);
    packet.join.size = job.size;
    if (packet.join.size)
        memcpy(&packet.join.request, job.data, job.size);
    int length = packet.join.size + 1 + offsetof(SessionJoin, request);
    job.claimed = 1;

    // The first phase sends greetings. A reply moves the session to the
    // second phase, where it sends the join message instead.
    int attempts = 0;
    int requests = 0;
    sockaddr_in local = {};
    local.sin_family = AF_INET;
    local.sin_addr.s_addr = htonl(INADDR_ANY);
    local.sin_port = htons(11000 + static_cast<unsigned short>(timeGetTime()) % 1000);
    bool bound = false;
    SOCKET socket = ::socket(AF_INET, SOCK_DGRAM, 0);
    if (socket != INVALID_SOCKET) {
        if (bind(socket, reinterpret_cast<sockaddr*>(&local), sizeof local) >= 0)
            bound = true;
        else
            closesocket(socket);
    }

    session.target_index = 0;
    bool active = true;
    if (session.targets.size()) {
        session.target = session.targets[0];
        do {
            EnterCriticalSection(&session.send_lock.section);
            if (session.status == 2) {
                hello.greeting.destination = session.target;
                hello.greeting.local = session.target;
                hello.greeting.port = 0;
                SendGreeting(session.socket, greeting, session.target);
                if (bound)
                    SendGreeting(socket, greeting, session.target);
                hello.greeting.local = session.previous_target;
                hello.greeting.port = attempts;
                SendGreeting(session.socket, greeting, session.previous_target);
                hello.greeting.port = session.unknown_024 + attempts;
                SendGreeting(session.socket, greeting, session.previous_target);
                if (bound) {
                    hello.greeting.port = ntohs(local.sin_port) + attempts;
                    SendGreeting(session.socket, greeting, session.previous_target);
                }
                if (attempts++ > 32) {
                    if (++session.target_index >= session.targets.size()) {
                        session.status = 6;
                    } else {
                        session.target = session.targets[session.target_index];
                        attempts = 0;
                    }
                }
                requests = 0;
            } else if (session.status == 3) {
                sendto(session.socket, joining.data, length, 0,
                       reinterpret_cast<const sockaddr*>(&session.target), sizeof session.target);
                if (requests++ > 100)
                    session.status = 6;
                attempts = 0;
            } else {
                active = false;
            }
            if (!session.running)
                session.status = 6;
            LeaveCriticalSection(&session.send_lock.section);
            WaitForSingleObject(thread, 128);
        } while (active);
    }
    if (bound)
        closesocket(socket);
    return 0;
}
