#include "game/network_roles.h"

bool CNetworkServer::Disconnected() {
    if (session.PeerExpired(0)) {
        session.ClosePeer(0);
        return true;
    }
    return false;
}
