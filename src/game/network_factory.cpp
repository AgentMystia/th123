#include "game/network_roles.h"
#include "game/state.h"

CNetworkBase* CreateHost() {
    return g_Network = new CNetworkServer;
}

CNetworkBase* CreateClient() {
    return g_Network = new CNetworkClient;
}
