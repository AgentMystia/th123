#pragma once

DWORD WINAPI ReceivePackets(void* owner);

namespace {
// One in-memory delivery per pass. No address is resolved or contacted.
struct Exchange {
    SessionMessage input;
    SessionMessage output;
    sockaddr_in source;
    sockaddr_in destination;
    int size;
    int reply_size;
    bool read;
};
Exchange* exchange;
}

extern "C" int WSAAPI recvfrom(SOCKET socket, char* buffer, int size, int flags,
                               sockaddr* from, int* address_size) {
    assert(session->running && socket == session->socket && !flags);
    assert(*address_size == sizeof(sockaddr_in) && size == sizeof(SessionMessage));
    if (native_workers) {
        // Stop releases the receive worker through SD_RECEIVE.
        assert(SetEvent(receiver_ready));
        assert(WaitForSingleObject(receiver_done, 5000) == WAIT_OBJECT_0);
        return SOCKET_ERROR;
    }
    assert(exchange);
    if (exchange->read) {
        session->running = false;
        return SOCKET_ERROR;
    }
    exchange->read = true;
    memcpy(buffer, &exchange->input, exchange->size);
    memcpy(from, &exchange->source, sizeof(exchange->source));
    return exchange->size;
}

static bool CaptureReply(const char* bytes, int count, const sockaddr* target) {
    if (!exchange)
        return false;
    assert(!exchange->reply_size && count > 0 && count <= sizeof(SessionMessage));
    exchange->reply_size = count;
    memcpy(&exchange->output, bytes, count);
    memcpy(&exchange->destination, target, sizeof(exchange->destination));
    return true;
}

static void Deliver(Exchange& frame, int size) {
    assert(size > 0 && size <= sizeof(frame.input));
    frame.read = false;
    frame.size = size;
    frame.reply_size = 0;
    exchange = &frame;
    session->running = true;
    assert(ReceivePackets(session) == 0);
    assert(frame.read && !session->running);
    assert(!session->peer_lock.section.RecursionCount);
    assert(!session->send_lock.section.RecursionCount);
    assert(!session->listener_lock.section.RecursionCount);
    exchange = 0;
}

class InitialPeers : public INetworkUDPEventProc {
public:
    virtual int Admission(unsigned index, int* flags, const SessionRequest*, unsigned size,
                          const SessionIdentity**, unsigned short*) {
        assert(index == session->peer_count && size == sizeof(SessionRequest));
        *flags = 0;
        return 0;
    }
};

// Both slot allocation and insertion in the multimap must come from the game
// object. Its private tree methods are not callable by an ordinary test unit.
static void AddPeers(SessionResources& current, unsigned int count) {
    current.peer_count = 0;
    if (!count)
        return;
    current.running = false;
    g_SocketUsers = 0;
    fail_startup = true;
    assert(!current.Open(LinkedVersion(), 12000));
    assert(current.peers.size() == 16 && !g_SocketUsers && !current.running);
    assert(count <= current.peers.size());
    used = 0;
    current.socket = 73;
    current.unknown_024 = 1;
    InitialPeers listener;
    current.SetListener(&listener);
    Exchange frame = {};
    frame.source.sin_family = AF_INET;
    frame.source.sin_addr.s_addr = 17;
    frame.input.kind = 5;
    frame.input.join.version = current.version;
    frame.input.join.size = sizeof(SessionRequest);
    for (unsigned int i = 0; i < count; ++i) {
        frame.source.sin_port = static_cast<unsigned short>(20 + i);
        Deliver(frame, 25 + sizeof(SessionRequest));
        assert(frame.reply_size == 13 && frame.output.kind == 6);
        assert(frame.output.accepted.id == i && current.peer_count == i + 1);
        Slot(i).reported_slots = 0;
    }
    current.SetListener(0);
}

class ReceivingListener : public INetworkUDPEventProc {
public:
    ReceivingListener() : joined(0), result(0), payloads(0), closed(0) {
        memset(&identity, 0, sizeof(identity));
        strcpy(identity.names[0], "red");
        strcpy(identity.names[1], "blue");
    }
    int joined;
    int result;
    int payloads;
    int closed;
    SessionIdentity identity;

    virtual int Admission(unsigned index, int* flags, const SessionRequest* request,
                          unsigned size, const SessionIdentity** detail, unsigned short* length) {
        assert(session->listener_lock.section.RecursionCount == 1);
        assert(session->peer_lock.section.RecursionCount == 1);
        assert(index == 2 && size == sizeof(SessionRequest));
        assert(request->playing && request->name_length == 3 && !strcmp(request->name, "red"));
        ++joined;
        *flags = 17;
        *detail = &identity;
        *length = sizeof(identity);
        return result;
    }
    virtual void Accepted(int flags, const SessionIdentity* detail, unsigned size) {
        assert(session->listener_lock.section.RecursionCount == 1);
        assert(session->send_lock.section.RecursionCount == 1);
        assert(session->status == 3 && !session->remote_misses);
        assert(flags == 17 && size == sizeof(identity));
        assert(!memcmp(detail, &identity, size));
        Record('A');
    }
    virtual void Rejected(int reason) {
        assert(session->listener_lock.section.RecursionCount == 1);
        assert(session->status == 3 && reason == 17);
        Record('R');
    }
    virtual void Receive(const unsigned char* data, unsigned size) {
        assert(session->listener_lock.section.RecursionCount == 1);
        assert(!session->send_lock.section.RecursionCount);
        assert(size == 2 && data[0] == 5 && data[1] == 6);
        ++payloads;
    }
    virtual void PeerMessage(unsigned index, const unsigned char* data, unsigned size) {
        assert(session->listener_lock.section.RecursionCount == 1);
        assert(!session->peer_lock.section.RecursionCount);
        assert(index == 1 && size == 2 && data[0] == 7 && data[1] == 8);
        ++payloads;
    }
    virtual void PeerClosed(unsigned index) {
        assert(session->listener_lock.section.RecursionCount == 1);
        assert(session->peer_lock.section.RecursionCount == 2);
        assert(index == 2 && Slot(index).id == -1);
        ++closed;
    }
};

static void CheckGreeting(Exchange& frame) {
    SessionMessage& data = frame.input;
    data.kind = 1;
    data.greeting.local = frame.source;
    data.greeting.destination = frame.source;
    Deliver(frame, 1 + sizeof(SessionGreeting));
    assert(frame.reply_size == 1 && frame.output.kind == 3);
    assert(frame.destination.sin_port == frame.source.sin_port);

    data.greeting.destination.sin_port = htons(42);
    data.greeting.port = 2;
    Deliver(frame, 1 + sizeof(SessionGreeting));
    assert(frame.reply_size == 21 && frame.output.kind == 2);
    assert(frame.output.sender.sin_port == htons(42));
    assert(frame.destination.sin_port == htons(42));
    data.greeting.port = 12000;
    Deliver(frame, 1 + sizeof(SessionGreeting));
    assert(frame.reply_size == 21 && frame.output.sender.sin_port == htons(12000));
    data = frame.output;
    Deliver(frame, 21);
    assert(frame.reply_size == 1 && frame.output.kind == 3);
    assert(frame.destination.sin_port == htons(12000));

    session->status = 2;
    data.kind = 3;
    Deliver(frame, 1);
    assert(!frame.reply_size && session->status == 3);
    assert(session->target.sin_port == frame.source.sin_port);
}

static void CheckResponse(Exchange& frame, ReceivingListener& listener) {
    SessionMessage& data = frame.input;
    data.kind = 7;
    data.reason = 17;
    Deliver(frame, 1 + sizeof(data.reason));
    assert(!strcmp(calls, "R") && session->status == 9);

    session->status = 3;
    session->remote_misses = 5;
    data.kind = 6;
    data.accepted.flags = 17;
    data.accepted.size = sizeof(listener.identity);
    data.accepted.identity = listener.identity;
    Deliver(frame, 13 + sizeof(listener.identity));
    assert(!strcmp(calls, "RA") && session->status == 0);
    assert(session->remote.sin_port == frame.source.sin_port);
    assert(session->remote.sin_addr.s_addr == frame.source.sin_addr.s_addr);
}

static void CheckMessages(Exchange& frame, ReceivingListener& listener) {
    SessionMessage& data = frame.input;
    session->remote_misses = 4;
    data.kind = 4;
    data.slots = 13;
    Deliver(frame, 5);
    assert(!session->remote_misses && session->remote_slots == 13);
    session->remote_misses = 5;
    data.kind = 13;
    data.data[0] = 5;
    data.data[1] = 6;
    Deliver(frame, 3);
    assert(!session->remote_misses && listener.payloads == 1);

    SessionPeer& peer = Slot(1);
    frame.source = peer.address;
    peer.state = 4;
    data.kind = 4;
    data.slots = 3;
    Deliver(frame, 5);
    assert(!peer.state && peer.reported_slots == 3);
    peer.state = 5;
    data.kind = 14;
    data.data[0] = 7;
    data.data[1] = 8;
    Deliver(frame, 3);
    assert(!peer.state && listener.payloads == 2);
}

static void CheckAdmission(Exchange& frame, ReceivingListener& listener) {
    frame.source.sin_port = 22;
    SessionMessage& data = frame.input;
    memset(&data, 0, sizeof(data));
    data.kind = 5;
    data.join.version = session->alternate;
    data.join.size = sizeof(SessionRequest);
    data.join.request.playing = true;
    data.join.request.name_length = 3;
    strcpy(data.join.request.name, "red");
    listener.result = 9;
    Deliver(frame, 25 + sizeof(SessionRequest));
    assert(frame.reply_size == 5 && frame.output.kind == 7 && frame.output.reason == 17);
    assert(session->peer_count == 2 && listener.joined == 1);
    listener.result = 0;
    data.join.version = session->version;
    Deliver(frame, 25 + sizeof(SessionRequest));
    assert(frame.reply_size == 13 + sizeof(SessionIdentity) && frame.output.kind == 6);
    assert(frame.output.accepted.id == 2 && frame.output.accepted.flags == 17);
    assert(!memcmp(&frame.output.accepted.identity, &listener.identity, sizeof(listener.identity)));
    assert(session->peer_count == 3 && Indexed(Slot(2)));
    assert(Slot(2).flags == 17 && frame.destination.sin_port == 22);

    // A repeat from the same participant reuses the slot without re-admission.
    Deliver(frame, 25 + sizeof(SessionRequest));
    assert(listener.joined == 2 && session->peer_count == 3);
    assert(frame.reply_size == 13 && frame.output.accepted.id == 2);

    session->peer_limit = 3;
    Slot(0).reported_slots = 0;
    Slot(2).reported_slots = 5;
    frame.source.sin_port = 23;
    Deliver(frame, 25 + sizeof(SessionRequest));
    assert(frame.output.kind == 8 && frame.reply_size == 1 + sizeof(SessionRedirect));
    assert(frame.output.redirect.count == 2);
    assert(frame.output.redirect.addresses[0].sin_port == 21);
    assert(frame.output.redirect.addresses[1].sin_port == 22);

    data = frame.output;
    sockaddr_in previous = session->target;
    Deliver(frame, 1 + sizeof(SessionRedirect));
    assert(!frame.reply_size && session->targets.size() == 2);
    assert(session->previous_target.sin_port == previous.sin_port);
    assert(session->target.sin_port == 21 && session->target_index == -1 && session->status == 2);

    frame.source.sin_port = 22;
    data.kind = 11;
    Deliver(frame, 1);
    assert(frame.reply_size == 1 && frame.output.kind == 11);
    assert(session->peer_count == 2 && listener.closed == 1);
}

static void CheckReceipt() {
    SessionResources current;
    session = &current;
    AddPeers(current, 2);
    current.socket = 73;
    current.alternate = StandaloneVersion();
    current.unknown_024 = 1;
    ReceivingListener listener;
    current.SetListener(&listener);

    Exchange frame = {};
    frame.source.sin_family = AF_INET;
    frame.source.sin_addr.s_addr = 17;
    frame.source.sin_port = htons(40);
    CheckGreeting(frame);
    CheckResponse(frame, listener);
    CheckMessages(frame, listener);
    CheckAdmission(frame, listener);
}
