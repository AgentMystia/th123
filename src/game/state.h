#pragma once

#include "game/mode.h"

// Shared storage behind the mode accessors and the match setup routines.
extern int g_GameMode;
extern int g_ReplayMode;
extern CNetworkBase* g_Network;
