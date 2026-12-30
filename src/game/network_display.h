#pragma once

#include "graphics/sprite.h"
#include "input/input_manager.h"
#include "network/session.h"

struct PlayerProfile;
struct MatchSetup;
class Replay;

// Each side owns a manager plus state used by the live session.
struct NetworkPlayerInput {
    CInputManagerEx manager;
    unsigned char unknown_068[0x7c - 0x68];
};

TH123_SIZE(NetworkPlayerInput, 0x7c);

// Partial layout for match input, names and replay selection.
class CNetworkBase {
public:
    virtual ~CNetworkBase();
    virtual void Unknown04() = 0;
    virtual void SubmitSetup(MatchSetup*) = 0;
    virtual bool ReadSetup(MatchSetup*) = 0;
    virtual void Unknown10() = 0;
    virtual void FinishSelection() = 0;
    virtual void Unknown18() = 0;
    virtual void PollInputs() = 0;
    virtual void Unknown20() = 0;
    virtual bool AdvanceFrame() = 0;
    virtual bool EnterScene(int scene) = 0;
    virtual void SetScene(int scene) = 0;
    virtual int PeerScene() = 0;
    virtual void SetDelay(int frames) = 0;
    virtual signed char FrameValue() = 0;
    virtual bool Disconnected() = 0;
    virtual bool SetupReady() = 0;

    void SetName(const char* name, bool allow_spectators);
    void CreateNameTextures();
    void BindInputs(CInputManager* manager, PlayerProfile* profile);

    void PollWatch();
    void CopyReplayInputs();
    void SaveWatchReplay();

    void MarkReplayEnd() {
        if (!replay_length) {
            replay_length = recorded_inputs.size();
        }
    }

    void ReleaseDisplay() {
        session.Stop();
        g_TextureManager.Release(name_textures[0]);
        g_TextureManager.Release(name_textures[1]);
    }

    char names[2][32];
    // The side flags and initial sentinels are set before the virtual call.
    unsigned char unknown_044[0x6c - 0x44];
    signed char unknown_06c;
    unsigned char unknown_06d[0x78 - 0x6d];
    signed char unknown_078;
    unsigned char unknown_079[0x80 - 0x79];
    bool unknown_080;
    bool unknown_081;
    unsigned char unknown_082[0x9c - 0x82];
    signed char unknown_09c;
    unsigned char unknown_09d[0xdc - 0x9d];
    CCriticalSection replay_lock;
    NetworkPlayerInput inputs[2];
    BattleController players[2];
    BattleController* local_player;
    CInputManager* source_input;
    CInputManager* selected_input;
    unsigned char unknown_20c[0x27c - 0x20c];
    TextureHandle name_textures[2];
    CSprite name_sprites[2];
    bool host_ready;
    unsigned char unknown_3ad[0x3b0 - 0x3ad];
    bool allow_spectators;
    unsigned char unknown_3b1[0x3b4 - 0x3b1];
    int reply;
    int standalone;
    SessionResources session;
    Replay* replay;
    bool unknown_6c0;
    int unknown_6c4;
    unsigned int replay_length;
    int unknown_6cc;
    std::deque<unsigned short> recorded_inputs;
};

TH123_OFFSET(CNetworkBase, names, 0x04);
TH123_OFFSET(CNetworkBase, unknown_06c, 0x6c);
TH123_OFFSET(CNetworkBase, unknown_078, 0x78);
TH123_OFFSET(CNetworkBase, unknown_080, 0x80);
TH123_OFFSET(CNetworkBase, unknown_081, 0x81);
TH123_OFFSET(CNetworkBase, unknown_09c, 0x9c);
TH123_OFFSET(CNetworkBase, replay_lock, 0xdc);
TH123_OFFSET(CNetworkBase, inputs, 0xf8);
TH123_OFFSET(CNetworkBase, players, 0x1f0);
TH123_OFFSET(CNetworkBase, local_player, 0x200);
TH123_OFFSET(CNetworkBase, source_input, 0x204);
TH123_OFFSET(CNetworkBase, selected_input, 0x208);
TH123_OFFSET(CNetworkBase, name_textures, 0x27c);
TH123_OFFSET(CNetworkBase, name_sprites, 0x284);
TH123_OFFSET(CNetworkBase, host_ready, 0x3ac);
TH123_OFFSET(CNetworkBase, allow_spectators, 0x3b0);
TH123_OFFSET(CNetworkBase, reply, 0x3b4);
TH123_OFFSET(CNetworkBase, standalone, 0x3b8);
TH123_OFFSET(CNetworkBase, session, 0x3bc);
TH123_OFFSET(CNetworkBase, replay, 0x6bc);
TH123_OFFSET(CNetworkBase, unknown_6c0, 0x6c0);
TH123_OFFSET(CNetworkBase, unknown_6c4, 0x6c4);
TH123_OFFSET(CNetworkBase, replay_length, 0x6c8);
TH123_OFFSET(CNetworkBase, unknown_6cc, 0x6cc);
TH123_OFFSET(CNetworkBase, recorded_inputs, 0x6d0);
