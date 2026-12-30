#pragma once

#include "network/session.h"

#include <assert.h>

// Use the startup group that constructs the critical sections and thread
// handles. No socket service or worker is started by the constructor.
static void CheckSessionLifetime() {
    CNetworkUDP* session = new CNetworkUDP;
    assert(!session->listener && !session->buffer && !session->buffer_size);
    assert(!session->monitor.handle && !session->receiver.handle);
    assert(!session->sender.handle && !session->request.handle);
    assert(session->by_address.empty() && session->unknown_15c.empty());
    // Both independently allocated sentinels must support lookup before insertion.
    assert(session->by_address.find(0) == session->by_address.end());
    assert(session->unknown_15c.find(0) == session->unknown_15c.end());
    assert(session->peers.empty() && session->targets.empty());
    assert(session->packets.empty() && session->packet_pool.storage.empty());
    assert(!session->packet_pool.generation);
    session->listener_lock.Enter();
    session->listener_lock.Leave();
    session->queue_lock.Enter();
    session->queue_lock.Leave();

    // The destructor owns a pending request even if no connection was made.
    session->buffer = new unsigned char[16];
    session->buffer_size = 16;
    CNetworkWinsock* base = session;
    delete base;
}
