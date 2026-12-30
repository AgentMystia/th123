#pragma once

#include "network/session.h"

// Each datagram starts with a byte selecting its payload. Structures within
// the payload retain the normal Win32 field alignment.
struct SessionGreeting {
    sockaddr_in local;
    sockaddr_in destination;
    unsigned short port;
    unsigned short unknown_022;
};

struct SessionJoin {
    SessionVersion version;
    unsigned short port;
    unsigned char slots;
    unsigned char unknown_013;
    unsigned short size;
    unsigned short unknown_016;
    SessionRequest request;
};

struct SessionAcceptance {
    unsigned char id;
    unsigned char unknown_001;
    unsigned short unknown_002;
    int flags;
    unsigned short size;
    unsigned short unknown_00a;
    SessionIdentity identity;
};

struct SessionRedirect {
    int count;
    sockaddr_in addresses[4];
};

#pragma pack(push, 1)
struct SessionMessage {
    unsigned char kind;
    union {
        SessionGreeting greeting;
        sockaddr_in sender;
        unsigned int slots;
        SessionJoin join;
        SessionAcceptance accepted;
        int reason;
        SessionRedirect redirect;
        unsigned char data[0x3ff];
    };
};
#pragma pack(pop)

TH123_SIZE(SessionGreeting, 36);
TH123_OFFSET(SessionGreeting, port, 0x20);
TH123_OFFSET(SessionJoin, port, 0x10);
TH123_OFFSET(SessionJoin, slots, 0x12);
TH123_OFFSET(SessionJoin, size, 20);
TH123_OFFSET(SessionJoin, request, 24);
TH123_OFFSET(SessionAcceptance, size, 8);
TH123_OFFSET(SessionAcceptance, identity, 12);
TH123_SIZE(SessionRedirect, 68);
TH123_SIZE(SessionMessage, 0x400);

inline SessionMessage& Message(NET_PACKET_UDP_BUFFER& packet) {
    return *reinterpret_cast<SessionMessage*>(packet.data);
}

static __forceinline void SendReply(SOCKET socket, const NET_PACKET_UDP_BUFFER& packet,
                                    int size, const sockaddr_in& target) {
    sendto(socket, packet.data, size, 0, reinterpret_cast<const sockaddr*>(&target), sizeof(target));
}
