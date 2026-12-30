#pragma once

DWORD WINAPI MonitorSession(void* session);
DWORD WINAPI SendPackets(void* session);

namespace {
enum RunMode { kNative, kDispatch, kHeartbeat };
RunMode mode;
unsigned int sent;
unsigned int slots;
}

// The worker creates and owns the auto-reset event. Read it atomically and
// bound the wait so an early exit cannot leave the test blocked forever.
static HANDLE WaitForWake(CNetworkUDP& current) {
    DWORD start = GetTickCount();
    while (GetTickCount() - start < 5000) {
        HANDLE event = InterlockedCompareExchangePointer(&current.wake, 0, 0);
        if (event)
            return event;
        Sleep(1);
    }
    assert(false);
    return 0;
}

static bool CheckDatagram(const char* data, int count, const sockaddr* address) {
    if (mode == kNative)
        return false;
    const sockaddr_in* destination = reinterpret_cast<const sockaddr_in*>(address);
    assert(!session->queue_lock.section.RecursionCount);
    if (mode == kDispatch) {
        assert(!session->peer_lock.section.RecursionCount);
        assert(!session->send_lock.section.RecursionCount);
        assert(count == 3 && sent < 3);
        if (!sent) {
            assert(destination->sin_port == 20 && data[0] == 13);
            assert(data[1] == 3 && data[2] == 4);
        } else if (sent == 1) {
            assert(destination->sin_port == 40 && data[0] == 14);
            assert(data[1] == 5 && data[2] == 6);
        } else {
            assert(data[0] == 14 && data[1] == 9 && data[2] == 6);
            session->running = false;
        }
    } else if (data[0] == 11) {
        assert(count == 1 && session->peer_lock.section.RecursionCount == 2);
        assert(destination->sin_port == 21 && sent == 2);
    } else {
        assert(count == 5 && data[0] == 4);
        unsigned int advertised;
        memcpy(&advertised, data + 1, sizeof(advertised));
        assert(advertised == slots);
        if (address == reinterpret_cast<sockaddr*>(&session->remote)) {
            assert(session->send_lock.section.RecursionCount == 1);
            assert(sent == 2 || sent == 3);
            session->running = false;
        } else {
            assert(session->peer_lock.section.RecursionCount == 1);
            assert(destination->sin_port == 20 + sent);
        }
    }
    ++sent;
    return true;
}

static void CheckQueueGrowth() {
    // No worker or socket. Each large record occupies its own deque block.
    CNetworkUDP current;
    current.wake = CreateEventA(0, FALSE, FALSE, 0);
    assert(current.wake);
    memset(&current.remote, 0, sizeof(current.remote));
    current.running = false;
    unsigned int serials[40] = {0};
    const NET_PACKET_UDP_BUFFER* stored[40];
    for (unsigned int i = 0; i < 40; ++i) {
        unsigned char value = static_cast<unsigned char>(i);
        current.QueueMessage(&value, 1, i, &serials[i]);
        stored[i] = current.packet_pool.Lookup(serials[i]);
        assert(stored[i]);
    }
    assert(current.packet_pool.storage.size() == 40 && current.packets.size() == 40);
    for (unsigned int i = 0; i < 40; ++i) {
        const NET_PACKET_UDP_BUFFER* packet = current.packet_pool.Lookup(serials[i]);
        assert(packet == stored[i]);
        assert(packet->interval == i && packet->length == 2);
        assert(packet->data[0] == 14 && packet->data[1] == static_cast<char>(i));
    }
    assert(CloseHandle(current.wake));
    current.wake = 0;
}

static void CheckQueue() {
    CNetworkUDP current;
    session = &current;
    AddPeers(current, 1);
    current.running = true;
    current.wake = CreateEventA(0, FALSE, FALSE, 0);
    assert(current.wake);
    current.socket = 73;
    memset(&current.remote, 0, sizeof(current.remote));
    current.remote.sin_port = 40;
    unsigned int ticket = 0;
    unsigned char data[] = {1, 2};

    // A vacant peer does not allocate, notify or change the replacement handle.
    current.QueuePeerMessage(2, data, 2, 4, &ticket);
    assert(!ticket && current.packets.empty() && current.packet_pool.entries.empty());
    assert(WaitForSingleObject(current.wake, 0) == WAIT_TIMEOUT);
    current.QueueMessage(data, 2, 4, &ticket);
    assert(WaitForSingleObject(current.wake, 0) == WAIT_OBJECT_0);
    ResourceHandle previous = ticket;
    assert(previous && current.packets.size() == 1 && current.packet_pool.Lookup(previous));
    data[0] = 3;
    data[1] = 4;
    current.QueuePeerMessage(0, data, 2, 60000, 0);
    data[0] = 5;
    data[1] = 6;
    current.QueueMessage(data, 2, 0, &ticket);
    assert(current.packets.size() == 2 && ticket != previous);
    assert(current.packet_pool.Lookup(ticket) && !current.packet_pool.Lookup(previous));
    // Reuse a retired slot with a fresh generation, age that packet well past
    // its lifetime and leave an obsolete ID in the queue just before the marker.
    unsigned int replacement = 0;
    current.QueueMessage(data, 2, 4, &replacement);
    ResourceHandle latest = replacement;
    assert(latest.parts.index == previous.parts.index && latest != previous);
    assert(current.packet_pool.Lookup(latest) && !current.packet_pool.Lookup(previous));
    current.packet_pool.Lookup(latest)->queued_at = timeGetTime() - 1000;
    current.packets.push_back(previous);
    data[0] = 9;
    current.QueueMessage(data, 2, 0, 0);
    memset(data, 0, sizeof(data));
    Slot(0).address.sin_port = 90;
    current.remote.sin_port = 91;
    assert(CloseHandle(current.wake));
    current.wake = 0;

    mode = kDispatch;
    sent = 0;
    HANDLE worker = CreateThread(0, 0, MonitorSession, &current, 0, 0);
    assert(worker);
    assert(SetEvent(WaitForWake(current)));
    assert(WaitForSingleObject(worker, 5000) == WAIT_OBJECT_0);
    assert(CloseHandle(worker));
    mode = kNative;
    assert(sent == 3);
    assert(current.packets.empty() && !current.wake && !current.running);
    assert(!current.packet_pool.Lookup(ticket) && !current.packet_pool.Lookup(latest));
    assert(current.packet_pool.free_slots.size() == 4);
}

static void CheckHeartbeat() {
    CNetworkUDP current;
    session = &current;
    AddPeers(current, 2);
    current.socket = 73;
    current.listener = 0;
    current.status = 0;
    current.remote_misses = 9;
    Slot(0).reported_slots = 7;
    Slot(1).reported_slots = 5;
    Slot(1).state = 9;
    Slot(2).reported_slots = 100;
    for (int pass = 0; pass < 2; ++pass) {
        current.peer_limit = pass ? 1 : 16;
        slots = pass ? 12 : 26;
        current.running = true;
        mode = kHeartbeat;
        sent = 0;
        HANDLE worker = CreateThread(0, 0, SendPackets, &current, 0, 0);
        assert(worker);
        assert(WaitForSingleObject(worker, 5000) == WAIT_OBJECT_0);
        assert(CloseHandle(worker));
        mode = kNative;
        assert(sent == unsigned(pass ? 4 : 3));
        assert(Slot(0).state == unsigned(pass + 1));
        assert(Slot(1).state == 10);
        assert(Slot(1).id == (pass ? -1 : 1));
        assert(current.peer_count == unsigned(pass ? 1 : 2));
        assert(current.remote_misses == unsigned(pass + 10));
        assert(current.status == (pass ? 6 : 0));
    }
}
