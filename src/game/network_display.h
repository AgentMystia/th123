#pragma once

#include "graphics/sprite.h"
#include "input/input_manager.h"

struct PlayerProfile;
class Replay;

// Partial layout for match input, names and replay selection. The virtual
// interface and the rest of the session state are still opaque.
class CNetworkBase {
public:
    void BindInputs(CInputManager* manager, PlayerProfile* profile);

    void* vtable;
    char names[2][32];
    unsigned char unknown_044[0x1f0 - 0x44];
    BattleController players[2];
    BattleController* local_player;
    unsigned char unknown_204[4];
    CInputManagerEx* selected_input;
    unsigned char unknown_20c[0x284 - 0x20c];
    CSprite name_sprites[2];
    unsigned char unknown_3ac[0x3b8 - 0x3ac];
    int standalone;
    unsigned char unknown_3bc[0x6bc - 0x3bc];
    Replay* replay;
};

TH123_OFFSET(CNetworkBase, names, 0x04);
TH123_OFFSET(CNetworkBase, players, 0x1f0);
TH123_OFFSET(CNetworkBase, local_player, 0x200);
TH123_OFFSET(CNetworkBase, selected_input, 0x208);
TH123_OFFSET(CNetworkBase, name_sprites, 0x284);
TH123_OFFSET(CNetworkBase, standalone, 0x3b8);
TH123_OFFSET(CNetworkBase, replay, 0x6bc);
