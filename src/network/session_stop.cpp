#include <winsock2.h>
#include "network/session.h"

unsigned int g_SocketUsers;

// Both the sender and the receive queue use space for a full datagram.
struct __declspec(align(8)) SessionPacket {
    unsigned char unknown_000[0x1c];
    char data[0x400];
};

void SessionResources::NotifyClose() {
    SessionPacket packet;
    const char kClose = 11;
    packet.data[0] = kClose;
    EnterCriticalSection(&send_lock.section);
    sendto(socket, packet.data, 1, 0, reinterpret_cast<sockaddr*>(&remote), sizeof(remote));
    LeaveCriticalSection(&send_lock.section);
    for (unsigned int i = 0; i < peers.size(); ++i) {
        ClosePeer(i);
    }
    status = 1;
}

void ReleaseSockets() {
    EnterCriticalSection(&g_SocketLock.section);
    if (g_SocketUsers > 0 && --g_SocketUsers == 0)
        WSACleanup();
    LeaveCriticalSection(&g_SocketLock.section);
}

void SessionResources::Stop() {
    if (!running)
        return;
    NotifyClose();
    running = false;
    SetEvent(wake);
    request.Join();
    sender.Join();
    shutdown(socket, SD_SEND);
    shutdown(socket, SD_RECEIVE);
    closesocket(socket);
    monitor.Join();
    receiver.Join();
    ReleaseSockets();
    if (buffer) {
        delete[] buffer;
        buffer = 0;
    }
}
