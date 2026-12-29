#pragma once

#include "graphics/sprite.h"
#include "input/input_manager.h"

struct PlayerProfile;
class Replay;

// Only the lifetime of this embedded resource is known.
struct SessionResources {
    void Stop();
    unsigned char unknown_000[0x300];
};

// Partial layout for match input, names and replay selection.
class CNetworkBase {
public:
    virtual ~CNetworkBase();
    virtual void Unknown04() = 0;
    virtual void Unknown08() = 0;
    virtual void Unknown0c() = 0;
    virtual void Unknown10() = 0;
    virtual void Unknown14() = 0;
    virtual void Unknown18() = 0;
    virtual void Unknown1c() = 0;
    virtual void Unknown20() = 0;
    virtual void Unknown24() = 0;
    virtual void Unknown28() = 0;
    virtual void Unknown2c() = 0;
    virtual void Unknown30() = 0;
    virtual void Unknown34() = 0;
    virtual signed char FrameValue() = 0;

    void BindInputs(CInputManager* manager, PlayerProfile* profile);

    void ReleaseDisplay() {
        session.Stop();
        g_TextureManager.Release(name_textures[0]);
        g_TextureManager.Release(name_textures[1]);
    }

    char names[2][32];
    unsigned char unknown_044[0x1f0 - 0x44];
    BattleController players[2];
    BattleController* local_player;
    unsigned char unknown_204[4];
    CInputManagerEx* selected_input;
    unsigned char unknown_20c[0x27c - 0x20c];
    TextureHandle name_textures[2];
    CSprite name_sprites[2];
    unsigned char unknown_3ac[0x3b8 - 0x3ac];
    int standalone;
    SessionResources session;
    Replay* replay;
};

TH123_OFFSET(CNetworkBase, names, 0x04);
TH123_OFFSET(CNetworkBase, players, 0x1f0);
TH123_OFFSET(CNetworkBase, local_player, 0x200);
TH123_OFFSET(CNetworkBase, selected_input, 0x208);
TH123_OFFSET(CNetworkBase, name_textures, 0x27c);
TH123_OFFSET(CNetworkBase, name_sprites, 0x284);
TH123_OFFSET(CNetworkBase, standalone, 0x3b8);
TH123_OFFSET(CNetworkBase, session, 0x3bc);
TH123_OFFSET(CNetworkBase, replay, 0x6bc);
