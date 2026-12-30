#pragma once

#include "core/critical_section.h"
#include "core/handle_manager.h"
#include "core/worker_thread.h"

#include <deque>
#include <map>
#include <vector>

struct SessionJoin;
struct SessionAcceptance;
struct SessionRedirect;

struct SessionVersion {
    unsigned words[4];
    int operator==(const SessionVersion& other) const;
};

struct SessionRequest {
    bool playing;
    unsigned char name_length;
    char name[32];
    unsigned char unknown_022[6];
};

TH123_SIZE(SessionVersion, 16);
TH123_SIZE(SessionRequest, 40);
TH123_OFFSET(SessionRequest, name, 2);

SessionVersion LinkedVersion();
SessionVersion StandaloneVersion();

extern CCriticalSection g_SocketLock;
extern unsigned int g_SocketUsers;
void ReleaseSockets();

#pragma pack(push, 1)
struct SessionHeartbeat {
    unsigned char kind;
    unsigned int slots;
};
#pragma pack(pop)

TH123_SIZE(SessionHeartbeat, 5);

// The sender owns these datagrams in a handle pool. Queues store only IDs.
struct NET_PACKET_UDP_BUFFER {
    sockaddr_in destination;
    DWORD queued_at;
    unsigned int interval;
    unsigned int length;
    union {
        char data[0x400];
        SessionHeartbeat heartbeat;
    };
};

TH123_SIZE(NET_PACKET_UDP_BUFFER, 0x41c);
TH123_OFFSET(NET_PACKET_UDP_BUFFER, data, 0x1c);

struct SessionPeer {
    sockaddr_in address;
    int id;
    unsigned int state;
    int flags;
    unsigned int reported_slots;
};

TH123_SIZE(SessionPeer, 0x20);
TH123_OFFSET(SessionPeer, id, 0x10);
TH123_OFFSET(SessionPeer, state, 0x14);
TH123_OFFSET(SessionPeer, flags, 0x18);
TH123_OFFSET(SessionPeer, reported_slots, 0x1c);

struct SessionIdentity {
    char names[2][32];
    int standalone;
};

TH123_SIZE(SessionIdentity, 0x44);

// The callback interface is a second base of both network roles. A listener is
// borrowed for the duration of a callback and is never deleted via this pointer.
class INetworkUDPEventProc {
public:
    virtual void Accepted(int, const SessionIdentity*, unsigned int) {}
    virtual void Rejected(int) {}
    virtual void Receive(const unsigned char*, unsigned int) {}
    virtual void PeerMessage(unsigned int, const unsigned char*, unsigned int) {}
    virtual int Admission(unsigned int, int*, const SessionRequest*, unsigned int,
                          const SessionIdentity**, unsigned short*) { return 9; }
    virtual void PeerClosed(unsigned int) {}
};

class CNetworkWinsock {
public:
    virtual ~CNetworkWinsock() {}
};

// The connection menu reads the status while waiting for a reply.
class CNetworkUDP : public CNetworkWinsock {
public:
    CNetworkUDP();
    virtual ~CNetworkUDP();

    typedef std::multimap<unsigned long, SessionPeer*> PeerIndex;
    // The second tree has two 32-bit fields per entry. Their purpose is unknown.
    typedef std::map<unsigned long, unsigned int> SecondaryIndex;

    bool Bind(unsigned short port);
    bool Open(const SessionVersion& version, unsigned short port);
    bool Request(const char* address, unsigned short port, const SessionRequest* request,
                 unsigned short size);
    void Stop();
    void Dispatch();
    void ReceiveDatagrams();
    void HandleJoin(const sockaddr_in& source, const SessionJoin& join);
    void HandleAccepted(const sockaddr_in& source, const SessionAcceptance& response);
    void HandleRejected(const int& reason);
    void HandleRedirect(const SessionRedirect& addresses);
    void QueueMessage(const unsigned char* data, unsigned int size, unsigned int interval,
                      unsigned int* serial);
    void QueuePeerMessage(unsigned int peer, const unsigned char* data, unsigned int size,
                          unsigned int interval, unsigned int* serial);
    int Status() const;
    void NotifyClose();
    PeerIndex::iterator FindPeer(const sockaddr_in& address);
    void ClosePeer(unsigned int index);
    bool PeerExpired(unsigned int index);
    void SetListener(INetworkUDPEventProc* value);

    SessionVersion version;
    SessionVersion alternate;
    unsigned short unknown_024;
    unsigned char unknown_026[2];
    SOCKET socket;
    sockaddr_in local;
    sockaddr_in target;
    sockaddr_in previous_target;
    WorkerThread monitor;
    WorkerThread receiver;
    WorkerThread sender;
    bool running;
    unsigned char unknown_075[3];
    unsigned char* buffer;
    unsigned short buffer_size;
    unsigned char unknown_07e[2];
    INetworkUDPEventProc* listener;
    CCriticalSection listener_lock;
    sockaddr_in requested;
    unsigned char unknown_0b0[0x10];
    sockaddr_in remote;
    unsigned int unknown_0d0;
    unsigned int remote_misses;
    unsigned int unknown_0d8;
    unsigned int remote_slots;
    CCriticalSection send_lock;
    PeerIndex by_address;
    std::vector<SessionPeer> peers;
    unsigned int peer_count;
    unsigned int peer_limit;
    CCriticalSection peer_lock;
    WorkerThread request;
    int status;
    int target_index;
    std::vector<sockaddr_in> targets;
    SecondaryIndex unknown_15c;
    std::deque<ResourceHandle> packets;
    CHandleManager<NET_PACKET_UDP_BUFFER> packet_pool;
    HANDLE wake;
    CCriticalSection queue_lock;
    unsigned char message[0x100];
};

TH123_SIZE(CNetworkWinsock, 4);
TH123_SIZE(CNetworkUDP, 0x300);
TH123_OFFSET(CNetworkUDP, version, 0x04);
TH123_OFFSET(CNetworkUDP, alternate, 0x14);
TH123_OFFSET(CNetworkUDP, unknown_024, 0x24);
TH123_OFFSET(CNetworkUDP, socket, 0x28);
TH123_OFFSET(CNetworkUDP, local, 0x2c);
TH123_OFFSET(CNetworkUDP, target, 0x3c);
TH123_OFFSET(CNetworkUDP, previous_target, 0x4c);
TH123_OFFSET(CNetworkUDP, monitor, 0x5c);
TH123_OFFSET(CNetworkUDP, receiver, 0x64);
TH123_OFFSET(CNetworkUDP, sender, 0x6c);
TH123_OFFSET(CNetworkUDP, running, 0x74);
TH123_OFFSET(CNetworkUDP, buffer, 0x78);
TH123_OFFSET(CNetworkUDP, buffer_size, 0x7c);
TH123_OFFSET(CNetworkUDP, listener, 0x80);
TH123_OFFSET(CNetworkUDP, listener_lock, 0x84);
TH123_OFFSET(CNetworkUDP, requested, 0xa0);
TH123_OFFSET(CNetworkUDP, remote, 0xc0);
TH123_OFFSET(CNetworkUDP, remote_misses, 0xd4);
TH123_OFFSET(CNetworkUDP, remote_slots, 0xdc);
TH123_OFFSET(CNetworkUDP, send_lock, 0xe0);
TH123_OFFSET(CNetworkUDP, by_address, 0xfc);
TH123_OFFSET(CNetworkUDP, peers, 0x108);
TH123_OFFSET(CNetworkUDP, peer_count, 0x118);
TH123_OFFSET(CNetworkUDP, peer_limit, 0x11c);
TH123_OFFSET(CNetworkUDP, peer_lock, 0x120);
TH123_OFFSET(CNetworkUDP, request, 0x13c);
TH123_OFFSET(CNetworkUDP, status, 0x144);
TH123_OFFSET(CNetworkUDP, target_index, 0x148);
TH123_OFFSET(CNetworkUDP, targets, 0x14c);
TH123_OFFSET(CNetworkUDP, unknown_15c, 0x15c);
TH123_OFFSET(CNetworkUDP, packets, 0x168);
TH123_OFFSET(CNetworkUDP, packet_pool, 0x17c);
TH123_OFFSET(CNetworkUDP, wake, 0x1e0);
TH123_OFFSET(CNetworkUDP, queue_lock, 0x1e4);
TH123_OFFSET(CNetworkUDP, message, 0x200);
