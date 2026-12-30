#define WINSOCK_API_LINKAGE
#include "session_fixture.h"

// Standalone network tests record join order using local thread methods.
CCriticalSection g_SocketLock;

bool WorkerThread::Start(LPTHREAD_START_ROUTINE, void*) {
    assert(false);
    return false;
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

static void Stop(unsigned int users, unsigned int count, const char* expected) {
    CNetworkUDP current;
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
    CNetworkUDP current;
    session = &current;
    used = 0;
    current.running = false;
    current.wake = 0;
    receiver_ready = CreateEventA(0, TRUE, FALSE, 0);
    receiver_done = CreateEventA(0, TRUE, FALSE, 0);
    assert(receiver_ready && receiver_done);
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
        assert(Slot(i).id == -1);
    assert(!memcmp(&current.version, &version, sizeof(version)));
    assert(!memcmp(&current.alternate, &version, sizeof(version)));

    Slot(5).id = 5;
    current.packets.push_back(ResourceHandle());
    version = StandaloneVersion();
    fail_startup = false;
    attempts = 0;
    assert(current.Open(version, 12000));
    assert(!strcmp(calls, "AAAADBMRT") && current.running && g_SocketUsers == 1);
    assert(current.packets.empty() && !current.buffer && Slot(5).id == -1);
    assert(!memcmp(&current.version, &version, sizeof(version)));
    assert(!memcmp(&current.alternate, &version, sizeof(version)));
    // Do not race Stop against publication of the auto-reset wake event.
    WaitForWake(current);
    assert(WaitForSingleObject(receiver_ready, 5000) == WAIT_OBJECT_0);
    current.Stop();
    assert(!strcmp(calls, "AAAADBMRTNqsSRCmrW"));
    assert(!current.running && !g_SocketUsers);
    assert(CloseHandle(receiver_ready));
    assert(CloseHandle(receiver_done));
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
    CheckQueueGrowth();
    CheckQueue();
    CheckHeartbeat();
    CheckReceipt();
    Stop(2, 2, "Na0b1qsSRCmr");
    Stop(1, 1, "Na0qsSRCmrW");
    Stop(0, 0, "NqsSRCmr");
    return 0;
}
