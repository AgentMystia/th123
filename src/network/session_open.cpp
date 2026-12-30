#include <winsock2.h>
#include "network/session.h"

WSADATA g_SocketData;

static void SocketError(const char* message) {
    char title[256];
    wsprintfA(title, "Winsock-Error:%05d %s", WSAGetLastError(), message);
    MessageBoxA(0, message, title, MB_OK);
}

// The first user makes two startup calls. Only the second return value is checked.
bool AcquireSockets() {
    EnterCriticalSection(&g_SocketLock.section);
    if (g_SocketUsers == 0) {
        WSAStartup(MAKEWORD(2, 0), &g_SocketData);
        int result = WSAStartup(MAKEWORD(2, 0), &g_SocketData);
        if (result) {
            switch (result) {
            case WSASYSNOTREADY: SocketError("WSASYSNOTREADY"); break;
            case WSAVERNOTSUPPORTED: SocketError("WSAVERNOTSUPPORTED"); break;
            case WSAEINPROGRESS: SocketError("WSAEINPROGRESS"); break;
            case WSAEPROCLIM: SocketError("WSAEPROCLIM"); break;
            case WSAEFAULT: SocketError("WSAEFAULT"); break;
            }
            LeaveCriticalSection(&g_SocketLock.section);
            return false;
        }
    }
    ++g_SocketUsers;
    LeaveCriticalSection(&g_SocketLock.section);
    return true;
}

bool SessionResources::Bind(unsigned short port) {
    local.sin_family = AF_INET;
    local.sin_port = htons(port);
    local.sin_addr.s_addr = INADDR_ANY;
    if (bind(socket, reinterpret_cast<sockaddr*>(&local), sizeof(local)) == SOCKET_ERROR) {
        SocketError("bindに失敗しました");
        return false;
    }
    return true;
}

DWORD WINAPI MonitorSession(void* session);
DWORD WINAPI ReceivePackets(void* session);
DWORD WINAPI SendPackets(void* session);

bool SessionResources::Open(const SessionVersion& selected, unsigned short port) {
    status = 1;
    unknown_11c = 16;
    // Only the id distinguishes a free slot. Other fields are filled on acceptance.
    SessionPeer empty;
    empty.id = -1;
    peers.assign(16, empty);
    peer_count = 0;
    version = selected;
    alternate = selected;
    if (!AcquireSockets())
        return false;
    socket = ::socket(AF_INET, SOCK_DGRAM, 0);
    if (socket == INVALID_SOCKET) {
        SocketError("ソケットの初期化に失敗しました");
        ReleaseSockets();
        return false;
    }
    if (!Bind(port)) {
        ReleaseSockets();
        return false;
    }
    if (buffer) {
        delete[] buffer;
        buffer = 0;
    }
    running = true;
    packets.clear();
    monitor.Launch(MonitorSession, this);
    SetThreadPriority(monitor.handle, THREAD_PRIORITY_TIME_CRITICAL);
    receiver.Launch(ReceivePackets, this);
    SetThreadPriority(receiver.handle, THREAD_PRIORITY_TIME_CRITICAL);
    sender.Launch(SendPackets, this);
    return true;
}
