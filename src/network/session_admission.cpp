#define WINSOCK_API_LINKAGE
#include <winsock2.h>
#include "network/session_message.h"
#include "core/pool_lock.h"
#include <assert.h>

__declspec(noinline) int SessionVersion::operator==(const SessionVersion& other) const {
    return memcmp(words, other.words, sizeof words) == 0;
}

void SessionResources::HandleJoin(const sockaddr_in& source, const SessionJoin& join) {
    if (!running || !peer_limit || !(version == join.version || alternate == join.version))
        return;
    NET_PACKET_UDP_BUFFER outgoing;
    SessionMessage& reply = Message(outgoing);
    const SessionIdentity* identity = 0;
    unsigned short size = 0;
    NativeSectionGuard guard(peer_lock);
    PeerIndex::iterator found = FindPeer(source);
    SessionPeer* peer = 0;
    if (found == by_address.end()) {
        if (peer_count >= peer_limit) {
            // Start at the smallest positive advertisement, then consider
            // at most four consecutive positions, wrapping at the last slot.
            unsigned int lowest = ~0u;
            unsigned int first;
            for (unsigned int i = 0; i < peers.size(); ++i) {
                if (peers[i].id != -1 && peers[i].reported_slots < lowest && peers[i].reported_slots > 0) {
                    lowest = peers[i].reported_slots;
                    first = i;
                }
            }
            if (lowest == ~0u)
                return;
            reply.kind = 8;
            int count = 0;
            for (unsigned int i = 0; i < peers.size() && i < 4; ++i) {
                unsigned int index = (first + i) % peers.size();
                if (peers[index].id != -1 && peers[index].reported_slots > 0) {
                    const int id = peers[index].id;
                    assert(id == static_cast<int>(index));
                    reply.redirect.addresses[count++] = peers[index].address;
                }
            }
            reply.redirect.count = count;
            SendReply(socket, outgoing, 1 + sizeof reply.redirect, source);
            return;
        } else {
            for (unsigned int i = 0; i < peers.size(); ++i) {
                if (peers[i].id != -1)
                    continue;
                NativeSectionGuard callbacks(listener_lock);
                if (listener) {
                    int flags;
                    const unsigned int bytes = join.size;
                    int result = listener->Admission(i, &flags, &join.request, bytes, &identity, &size);
                    if (result == 0) {
                        peers[i].address = source;
                        peers[i].id = i;
                        peers[i].state = 0;
                        peers[i].flags = flags;
                        found = by_address.insert(std::make_pair(source.sin_addr.s_addr, &peers[i]));
                        peer = &peers[i];
                        ++peer_count;
                        break;
                    }
                    if (result == 9) {
                        reply.kind = 7;
                        reply.reason = flags;
                        SendReply(socket, outgoing, 1 + sizeof reply.reason, source);
                        return;
                    }
                }
            }
        }
    } else {
        peer = (*found).second;
    }
    if (!peer)
        return;

    reply.kind = 6;
    const int length = 13 + size;
    reply.accepted.id = static_cast<unsigned char>((*found).second->id);
    reply.accepted.unknown_002 = unknown_024;
    reply.accepted.flags = (*found).second->flags;
    reply.accepted.size = size;
    if (identity)
        memcpy(&reply.accepted.identity, identity, size);
    SendReply(socket, outgoing, length, peer->address);
}
