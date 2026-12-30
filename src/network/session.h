#pragma once

#include "core/critical_section.h"
#include "core/worker_thread.h"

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

struct SessionPeer {
    sockaddr_in address;
    int id;
    int state;
    unsigned char unknown_018[8];
};

TH123_SIZE(SessionPeer, 0x20);

// The connection menu reads the status while waiting for a reply.
struct SessionResources {
    bool Open(const SessionVersion& version, unsigned short port);
    bool Request(const char* address, unsigned short port, const SessionRequest& request,
                 unsigned short size);
    void Stop();
    int Status() const;
    void NotifyClose();
    void ClosePeer(unsigned int index);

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
    unsigned char unknown_07c[0xc0 - 0x7c];
    sockaddr_in remote;
    unsigned char unknown_0d0[0xe0 - 0xd0];
    CCriticalSection send_lock;
    unsigned char unknown_0fc[0x108 - 0xfc];
    std::vector<SessionPeer> peers;
    unsigned char unknown_118[4];
    int unknown_11c;
    unsigned char unknown_120[0x13c - 0x120];
    WorkerThread request;
    int status;
    unsigned char unknown_148[0x1e0 - 0x148];
    HANDLE wake;
    unsigned char unknown_1e4[0x300 - 0x1e4];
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
TH123_OFFSET(SessionResources, remote, 0xc0);
TH123_OFFSET(SessionResources, send_lock, 0xe0);
TH123_OFFSET(SessionResources, peers, 0x108);
TH123_OFFSET(SessionResources, unknown_11c, 0x11c);
TH123_OFFSET(SessionResources, request, 0x13c);
TH123_OFFSET(SessionResources, status, 0x144);
TH123_OFFSET(SessionResources, wake, 0x1e0);
