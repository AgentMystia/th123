#include "game/network_display.h"

void CNetworkBase::SetName(const char* name, bool spectators) {
    strcpy_s(identity.names[0], sizeof identity.names[0], name);
    allow_spectators = spectators;
}
