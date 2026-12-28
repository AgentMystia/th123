#include "game/state.h"
#include "battle/match_setup.h"

CNetworkBase* g_Network;
int g_GameMode;
int g_ReplayMode;
MatchSetup g_MatchSetup;

int GameMode() {
    return g_GameMode;
}

MatchSetup* GetMatchSetup() {
    return &g_MatchSetup;
}

int ReplayMode() {
    return g_ReplayMode;
}

void SetReplayMode(int mode) {
    g_ReplayMode = mode;
}

CNetworkBase* CurrentNetwork() {
    return g_Network;
}
