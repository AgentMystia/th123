#pragma once

class CNetworkBase;

enum ReplayState {
    kReplayOff,
    kReplayRecord,
    kReplayPlayback
};

int GameMode();
int ReplayMode();
void SetReplayMode(int mode);
CNetworkBase* CurrentNetwork();
void CloseNetwork();
CNetworkBase* CreateHost();
CNetworkBase* CreateClient();
