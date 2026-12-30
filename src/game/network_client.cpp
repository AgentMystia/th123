#include "game/network_roles.h"

bool CNetworkClient::Disconnected() {
    int status = session.Status();
    if (!status)
        return false;
    if (status == 2)
        return false;
    if (status == 3)
        return false;
    return true;
}

bool CNetworkClient::SetupReady() {
    state_lock.Enter();
    bool ready = setup_ready;
    state_lock.Leave();
    if (ready)
        return true;
    state_lock.Enter();
    Queue(input_packet, 80, true);
    state_lock.Leave();
    return false;
}

void CNetworkClient::Accepted(int flags, const SessionIdentity* data, unsigned int) {
    reply = flags;
    if (flags & 1) {
        spectator = 1;
        session.unknown_11c = 4;
    } else {
        spectator = 0;
    }
    allow_spectators = (flags & 0x10u) > 0;
    identity = *data;
    standalone = identity.standalone;
}

void CNetworkClient::Rejected(int reason) {
    reply = reason;
}

int CNetworkClient::Admission(unsigned int, int* flags, const SessionRequest* request,
                              unsigned int, const SessionIdentity** info, unsigned short* length) {
    if (request->playing) {
        *flags = allow_spectators;
        return 9;
    }
    if (!allow_spectators) {
        *flags = 0;
        return 9;
    }
    *flags = 0x11;
    *info = &identity;
    *length = sizeof identity;
    return 0;
}
