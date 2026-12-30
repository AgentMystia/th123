#include "game/save_replay.h"
#include "game/network_display.h"
#include "game/state.h"
#include "input/profile.h"
#include "replay/replay.h"

void SaveCurrentReplay() {
    if (g_ReplayMode == kReplayRecord) {
        char path[MAX_PATH];
        if (g_Network) {
            g_Replay.MakePath(path, g_Network->identity.names[0], g_Network->identity.names[1]);
        } else {
            g_Replay.MakePath(path, g_PlayerProfiles[0].display_name.c_str(),
                              g_PlayerProfiles[1].display_name.c_str());
        }
        g_Replay.Save(path);
    }
}
