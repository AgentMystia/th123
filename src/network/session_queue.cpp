// The queued and periodic workers call Winsock through its import thunk.
// Immediate disconnect notices in session_stop.cpp use the IAT directly.
#define WINSOCK_API_LINKAGE
#include <winsock2.h>
#include "network/session.h"
#include "core/handle_manager_impl.h"

// Keep the VC8 container entry points shared across the queue and the pool.
template __declspec(noinline) ResourceHandle** std::_Allocate(size_t, ResourceHandle**);
template __declspec(noinline) NET_PACKET_UDP_BUFFER*& std::vector<NET_PACKET_UDP_BUFFER*>::at(size_t);
template __declspec(noinline) void std::deque<ResourceHandle>::push_back(const ResourceHandle&);

// Called with the queue locked. Wake the worker only after releasing it.
static __forceinline void Publish(SessionResources& session, const ResourceHandle& id) {
    session.packets.push_back(id);
    LeaveCriticalSection(&session.queue_lock.section);
    SetEvent(session.wake);
}

static __forceinline NET_PACKET_UDP_BUFFER* NewMessage(SessionResources& session, ResourceHandle& id,
                                                     char kind, unsigned int interval) {
    NET_PACKET_UDP_BUFFER* packet = session.packet_pool.Allocate(&id);
    packet->data[0] = kind;
    packet->interval = interval;
    packet->queued_at = timeGetTime();
    return packet;
}

// A serial requests replacement of the previous unsent packet. Leave the
// scan at each call site so VC8 keeps the shared pool release out of line.
void SessionResources::QueueMessage(const unsigned char* data, unsigned int size,
                                    unsigned int interval, unsigned int* serial) {
    ResourceHandle id;
    NET_PACKET_UDP_BUFFER* packet = NewMessage(*this, id, 14, interval);
    EnterCriticalSection(&send_lock.section);
    packet->destination = remote;
    LeaveCriticalSection(&send_lock.section);
    memcpy(packet->data + 1, data, size);
    packet->length = size + 1;
    EnterCriticalSection(&queue_lock.section);
    if (serial) {
        for (std::deque<ResourceHandle>::iterator it = packets.begin(); it != packets.end(); ++it) {
            if (*it == *serial) {
                packet_pool.Free(*it);
                packets.erase(it);
                break;
            }
            if (!running)
                break;
        }
        *serial = id;
    }
    Publish(*this, id);
}

void SessionResources::QueuePeerMessage(unsigned int peer, const unsigned char* data,
                                        unsigned int size, unsigned int interval, unsigned int* serial) {
    if (peers[peer].id == -1)
        return;
    ResourceHandle id;
    NET_PACKET_UDP_BUFFER* packet = NewMessage(*this, id, 13, interval);
    EnterCriticalSection(&peer_lock.section);
    packet->destination = peers[peer].address;
    LeaveCriticalSection(&peer_lock.section);
    memcpy(packet->data + 1, data, size);
    packet->length = size + 1;
    EnterCriticalSection(&queue_lock.section);
    if (serial) {
        for (std::deque<ResourceHandle>::iterator it = packets.begin(); it != packets.end(); ++it) {
            if (*it == *serial) {
                packet_pool.Free(*it);
                packets.erase(it);
                break;
            }
            if (!running)
                break;
        }
        *serial = id;
    }
    Publish(*this, id);
}

static __forceinline void Send(SOCKET socket, NET_PACKET_UDP_BUFFER& packet) {
    sendto(socket, packet.data, packet.length, 0,
           reinterpret_cast<sockaddr*>(&packet.destination), sizeof(packet.destination));
}

void SessionResources::Dispatch() {
    wake = CreateEventA(0, FALSE, FALSE, 0);
    while (running) {
        WaitForSingleObject(wake, INFINITE);
        while (running) {
            EnterCriticalSection(&queue_lock.section);
            ResourceHandle id;
            if (!packets.empty()) {
                id = packets.front();
                packets.pop_front();
            } else {
                id = 0;
            }
            LeaveCriticalSection(&queue_lock.section);
            if (!id)
                break;

            NET_PACKET_UDP_BUFFER* packet = packet_pool.Lookup(id);
            if (packet) {
                // Unsigned subtraction also handles the tick counter wrapping.
                // Zero disables expiry. Drop a timed packet at its deadline.
                if (packet->interval) {
                    if (timeGetTime() - packet->queued_at < packet->interval) {
                        Send(socket, *packet);
                    }
                } else {
                    Send(socket, *packet);
                }
                packet_pool.Free(id);
            }
        }
    }
    CloseHandle(wake);
    wake = 0;
}

DWORD WINAPI MonitorSession(void* session) {
    static_cast<SessionResources*>(session)->Dispatch();
    return 0;
}

DWORD WINAPI SendPackets(void* owner) {
    SessionResources& session = *static_cast<SessionResources*>(owner);
    HANDLE timer = CreateEventA(0, FALSE, FALSE, 0);
    __declspec(align(8)) NET_PACKET_UDP_BUFFER packet;
    SessionHeartbeat& message = packet.heartbeat;
    message.kind = 4;
    unsigned int i;
    while (session.running) {
        // Pace the active peers and the upstream endpoint over half a second.
        DWORD delay = 500 / (session.peer_count + 1) + 1;
        if (session.peer_limit < session.peer_count)
            message.slots = 0;
        else
            message.slots = session.peer_limit - session.peer_count;
        EnterCriticalSection(&session.peer_lock.section);
        for (i = 0; i < session.peers.size(); ++i) {
            if (session.peers[i].id != -1)
                message.slots += session.peers[i].reported_slots;
        }
        LeaveCriticalSection(&session.peer_lock.section);

        for (i = 0; i < session.peers.size(); ++i) {
            CCriticalSection& lock = session.peer_lock;
            EnterCriticalSection(&lock.section);
            if (session.peers[i].id != -1) {
                sendto(session.socket, packet.data, sizeof(packet.heartbeat), 0,
                       reinterpret_cast<sockaddr*>(&session.peers[i].address), sizeof(sockaddr_in));
                if (session.peers[i].state++ >= 10)
                    session.ClosePeer(i);
                LeaveCriticalSection(&lock.section);
                WaitForSingleObject(timer, delay);
            } else {
                LeaveCriticalSection(&lock.section);
            }
        }

        EnterCriticalSection(&session.send_lock.section);
        if (session.status == 0) {
            sendto(session.socket, packet.data, sizeof(packet.heartbeat), 0,
                   reinterpret_cast<sockaddr*>(&session.remote), sizeof(sockaddr_in));
            if (session.remote_misses++ >= 10)
                session.status = 6;
        }
        LeaveCriticalSection(&session.send_lock.section);
        WaitForSingleObject(timer, delay);
    }
    CloseHandle(timer);
    return 0;
}
