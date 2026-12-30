#pragma once

#include "core/critical_section.h"
#include "core/worker_thread.h"

#include <deque>
#include <map>
#include <vector>

struct SessionVersion {
    unsigned words[4];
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

// Receive queue entries hold one datagram and the sender information.
struct SessionPacket {
    unsigned __int64 unknown_000;
    unsigned char unknown_008[0x14];
    char data[0x400];
};

TH123_SIZE(SessionPacket, 0x420);

struct SessionPeer {
    sockaddr_in address;
    int id;
    unsigned int state;
    unsigned char unknown_018[8];
};

TH123_SIZE(SessionPeer, 0x20);
TH123_OFFSET(SessionPeer, id, 0x10);
TH123_OFFSET(SessionPeer, state, 0x14);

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

// The connection menu reads the status while waiting for a reply.
struct SessionResources {
    typedef std::multimap<unsigned long, SessionPeer*> PeerIndex;

    bool Bind(unsigned short port);
    bool Open(const SessionVersion& version, unsigned short port);
    bool Request(const char* address, unsigned short port, const SessionRequest& request,
                 unsigned short size);
    void Stop();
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

    unsigned char unknown_000[4];
    SessionVersion version;
    SessionVersion alternate;
    unsigned char unknown_024[4];
    SOCKET socket;
    sockaddr_in local;
    unsigned char unknown_03c[0x5c - 0x3c];
    WorkerThread monitor;
    WorkerThread receiver;
    WorkerThread sender;
    bool running;
    unsigned char unknown_075[3];
    unsigned char* buffer;
    unsigned char unknown_07c[4];
    INetworkUDPEventProc* listener;
    CCriticalSection listener_lock;
    unsigned char unknown_0a0[0xc0 - 0xa0];
    sockaddr_in remote;
    unsigned char unknown_0d0[0xe0 - 0xd0];
    CCriticalSection send_lock;
    PeerIndex by_address;
    std::vector<SessionPeer> peers;
    unsigned int peer_count;
    int unknown_11c;
    CCriticalSection peer_lock;
    WorkerThread request;
    int status;
    unsigned char unknown_148[0x168 - 0x148];
    std::deque<SessionPacket> packets;
    unsigned char unknown_17c[0x1e0 - 0x17c];
    HANDLE wake;
    unsigned char unknown_1e4[0x200 - 0x1e4];
    unsigned char message[0x100];
};

TH123_SIZE(SessionResources, 0x300);
TH123_OFFSET(SessionResources, version, 0x04);
TH123_OFFSET(SessionResources, alternate, 0x14);
TH123_OFFSET(SessionResources, socket, 0x28);
TH123_OFFSET(SessionResources, monitor, 0x5c);
TH123_OFFSET(SessionResources, receiver, 0x64);
TH123_OFFSET(SessionResources, sender, 0x6c);
TH123_OFFSET(SessionResources, running, 0x74);
TH123_OFFSET(SessionResources, buffer, 0x78);
TH123_OFFSET(SessionResources, listener, 0x80);
TH123_OFFSET(SessionResources, listener_lock, 0x84);
TH123_OFFSET(SessionResources, remote, 0xc0);
TH123_OFFSET(SessionResources, send_lock, 0xe0);
TH123_OFFSET(SessionResources, by_address, 0xfc);
TH123_OFFSET(SessionResources, peers, 0x108);
TH123_OFFSET(SessionResources, peer_count, 0x118);
TH123_OFFSET(SessionResources, unknown_11c, 0x11c);
TH123_OFFSET(SessionResources, peer_lock, 0x120);
TH123_OFFSET(SessionResources, request, 0x13c);
TH123_OFFSET(SessionResources, status, 0x144);
TH123_OFFSET(SessionResources, packets, 0x168);
TH123_OFFSET(SessionResources, wake, 0x1e0);
TH123_OFFSET(SessionResources, message, 0x200);
