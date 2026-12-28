#pragma once

class CNetworkBase;

int GameMode();
int ReplayMode();
void SetReplayMode(int mode);
CNetworkBase* CurrentNetwork();
void CloseNetwork();
