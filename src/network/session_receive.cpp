#define WINSOCK_API_LINKAGE
#include <winsock2.h>
#include "network/session_message.h"
#include "core/pool_lock.h"

// HandleRedirect retains a real vector push, even when compiled without
// the separate outgoing request worker.
template __declspec(noinline) void std::vector<sockaddr_in>::push_back(const sockaddr_in&);

static __forceinline bool SameAddress(const sockaddr_in& a, const sockaddr_in& b) {
    return a.sin_addr.s_addr == b.sin_addr.s_addr && a.sin_port == b.sin_port;
}

// Only the upstream heartbeat enters through the out-of-line native guard
// constructor. Its release is still inlined, like the other send_lock scopes.
class RemoteHeartbeatGuard : private NativeSectionGuard {
public:
    __forceinline explicit RemoteHeartbeatGuard(SessionResources& session);
};

#pragma inline_depth(0)
__forceinline RemoteHeartbeatGuard::RemoteHeartbeatGuard(SessionResources& session)
    : NativeSectionGuard(session.send_lock) {}
#pragma inline_depth()

DWORD WINAPI ReceivePackets(void* owner) {
    static_cast<SessionResources*>(owner)->ReceiveDatagrams();
    return 0;
}

void SessionResources::ReceiveDatagrams() {
    __declspec(align(8)) NET_PACKET_UDP_BUFFER incoming;
    __declspec(align(8)) NET_PACKET_UDP_BUFFER outgoing;
    sockaddr_in source;
    memset(incoming.data, 0, sizeof incoming.data);
    int address_size = sizeof source;
    SessionMessage& packet = Message(incoming);
    SessionMessage& reply = Message(outgoing);
    while (running) {
        int received = recvfrom(socket, incoming.data, sizeof incoming.data, 0,
                                reinterpret_cast<sockaddr*>(&source), &address_size);
        // The unsigned comparison also skips SOCKET_ERROR.
        if (static_cast<unsigned int>(received) > sizeof incoming.data - 1)
            continue;
        int length = received - 1;
        switch (packet.kind) {
        case 4:
            if (length == sizeof packet.slots) {
                {
                    NativeSectionGuard guard(peer_lock);
                    PeerIndex::iterator found = FindPeer(source);
                    if (found != by_address.end()) {
                        found->second->reported_slots = packet.slots;
                        found->second->state = 0;
                        break;
                    }
                }
                RemoteHeartbeatGuard guard(*this);
                if (SameAddress(remote, source)) {
                    remote_slots = packet.slots;
                    remote_misses = 0;
                }
            }
            break;
        case 1:
            if (length == sizeof packet.greeting) {
                const SessionGreeting& greeting = packet.greeting;
                if (SameAddress(greeting.destination, greeting.local)) {
                    reply.kind = 3;
                    SendReply(socket, outgoing, 1, source);
                } else {
                    reply.kind = 2;
                    reply.sender = source;
                    if (greeting.port < 1024)
                        reply.sender.sin_port = htons(ntohs(source.sin_port) + greeting.port);
                    else
                        reply.sender.sin_port = htons(greeting.port);
                    SendReply(socket, outgoing, 21, greeting.destination);
                }
            }
            break;
        case 2:
            if (length == 20) {
                reply.kind = 3;
                SendReply(socket, outgoing, 1, packet.sender);
            }
            break;
        case 3: {
            NativeSectionGuard guard(send_lock);
            target = source;
            if (status == 2)
                status = 3;
            break;
        }
        case 5:
            if (length == 24 + packet.join.size)
                HandleJoin(source, packet.join);
            break;
        case 6:
            if (length == 12 + packet.accepted.size)
                HandleAccepted(source, packet.accepted);
            break;
        case 7:
            if (length == sizeof packet.reason && status == 3)
                HandleRejected(packet.reason);
            break;
        case 8:
            if (length == sizeof packet.redirect)
                HandleRedirect(packet.redirect);
            break;
        case 11: {
            {
                NativeSectionGuard guard(peer_lock);
                PeerIndex::iterator found = FindPeer(source);
                if (found != by_address.end()) {
                    ClosePeer(found->second->id);
                    break;
                }
            }
            NativeSectionGuard guard(send_lock);
            if (SameAddress(remote, source))
                Request(0, 0, 0, 0xffff);
            break;
        }
        case 13: {
            {
                NativeSectionGuard guard(send_lock);
                if (SameAddress(remote, source))
                    remote_misses = 0;
                else
                    break;
            }
            NativeSectionGuard callbacks(listener_lock);
            if (listener)
                listener->Receive(packet.data, received - 1);
            break;
        }
        case 14: {
            int id;
            {
                NativeSectionGuard guard(peer_lock);
                PeerIndex::iterator found = FindPeer(source);
                if (found == by_address.end())
                    break;
                found->second->state = 0;
                id = found->second->id;
            }
            NativeSectionGuard callbacks(listener_lock);
            if (listener)
                listener->PeerMessage(id, packet.data, received - 1);
            break;
        }
        }
    }
}

void SessionResources::HandleAccepted(const sockaddr_in& source, const SessionAcceptance& response) {
    if (status != 3)
        return;
    NativeSectionGuard guard(send_lock);
    remote = source;
    remote_misses = 0;
    NativeSectionGuard callbacks(listener_lock);
    if (listener)
        listener->Accepted(response.flags, &response.identity, response.size);
    status = 0;
}

void SessionResources::HandleRejected(const int& reason) {
    NativeSectionGuard callbacks(listener_lock);
    if (listener)
        listener->Rejected(reason);
    status = 9;
}

void SessionResources::HandleRedirect(const SessionRedirect& addresses) {
    NativeSectionGuard guard(send_lock);
    int count = addresses.count > 4 ? 4 : addresses.count;
    for (int i = 0; i < count; ++i) {
        if (SameAddress(target, addresses.addresses[i]))
            return;
    }
    previous_target = target;
    target = addresses.addresses[0];
    target_index = -1;
    targets.clear();
    for (int i = 0; i < count; ++i)
        targets.push_back(addresses.addresses[i]);
    status = 2;
}
