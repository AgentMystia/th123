#pragma once

#include "battle/match_setup.h"
#include "game/network_packets.h"
#include "graphics/sprite.h"
#include "input/input_manager.h"
#include "network/session.h"

struct PlayerProfile;
class Replay;

// Each side owns a manager plus state used by the live session.
struct NetworkPlayerInput {
    NetworkPlayerInput();

    void Append(unsigned short value) {
        pending.push_back(value);
    }

    void Advance();

    void Reset() {
        pending.clear();
        manager.Clear();
    }

    CInputManagerEx manager;
    std::deque<unsigned short> pending;
};

TH123_SIZE(NetworkPlayerInput, 0x7c);

// Partial layout for match input, names and replay selection.
class CNetworkBase {
public:
    CNetworkBase();
    virtual ~CNetworkBase();
    virtual void Reset();
    virtual void SubmitSetup(MatchSetup*) = 0;
    virtual bool ReadSetup(MatchSetup*) = 0;
    virtual void SendSetup() = 0;
    virtual void FinishSelection() = 0;
    virtual void ReceiveSetup(const CDPP_ACK_INFO*) = 0;
    virtual void PollInputs() = 0;
    virtual void ReceiveInputs(CDPP_INPUT*) = 0;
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

    __forceinline void Queue(IPacket& packet, unsigned int interval, bool track) {
        session.QueueMessage(session.message, packet.Write(session.message), interval,
                             track ? &packet.serial.value : 0);
    }

    __forceinline void QueuePeer(IPacket& packet, unsigned int interval, bool track, unsigned int peer = 0) {
        session.QueuePeerMessage(peer, session.message, packet.Write(session.message), interval,
                                 track ? &packet.serial.value : 0);
    }

    unsigned int SampleButtons() const {
        return static_cast<CInputManagerEx*>(selected_input)->output & 0x3ff;
    }

    __forceinline void CopySetup(MatchSetup& match) {
        match.players[0] = setup.players[0];
        match.players[1] = setup.players[1];
        match.music = setup.music;
        match.stage = setup.stage;
        match.seed = setup.seed;
        received_deck = false;
    }

    void SendUntracked(IPacket& packet, unsigned int interval);
    void SendTracked(IPacket& packet, unsigned int interval);
    void SendTrackedPeer(unsigned int peer, IPacket& packet, unsigned int interval);
    void PollWatch();
    void SendReplay(unsigned int peer, const CDPP_REQ_REPLAY* request);
    void ReceiveReplay(CDPP_REPLAY* packet);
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

    SessionIdentity identity;
    CCriticalSection state_lock;
    CDPP_SCENE server_scene;
    CDPP_SCENE client_scene;
    unsigned short buttons[2];
    signed char delay[2];
    signed char burst_frames;
    signed char wait_frames;
    int extra_frames;
    int missed_frames;
    int frame_corrections;
    CDPP_INPUT input_packet;
    std::deque<unsigned short> queues[2];
    CCriticalSection replay_lock;
    NetworkPlayerInput inputs[2];
    BattleController players[2];
    BattleController* local_player;
    CInputManager* source_input;
    CInputManager* selected_input;
    MatchSetup setup;
    CCriticalSection setup_lock;
    TextureHandle name_textures[2];
    CSprite name_sprites[2];
    bool host_ready;
    bool received_deck;
    bool submitted;
    bool setup_ready;
    bool allow_spectators;
    unsigned char unknown_3b1[0x3b4 - 0x3b1];
    int reply;
    int standalone;
    SessionResources session;
    Replay* replay;
    unsigned char replay_id;
    int replay_offset;
    unsigned int replay_length;
    int catchup_frames;
    std::deque<unsigned short> recorded_inputs;
};

TH123_SIZE(CNetworkBase, 0x6e4);
TH123_OFFSET(CNetworkBase, identity, 0x04);
TH123_OFFSET(CNetworkBase, state_lock, 0x48);
TH123_OFFSET(CNetworkBase, server_scene, 0x64);
TH123_OFFSET(CNetworkBase, client_scene, 0x70);
TH123_OFFSET(CNetworkBase, buttons, 0x7c);
TH123_OFFSET(CNetworkBase, delay, 0x80);
TH123_OFFSET(CNetworkBase, burst_frames, 0x82);
TH123_OFFSET(CNetworkBase, wait_frames, 0x83);
TH123_OFFSET(CNetworkBase, frame_corrections, 0x8c);
TH123_OFFSET(CNetworkBase, input_packet, 0x90);
TH123_OFFSET(CNetworkBase, queues, 0xb4);
TH123_OFFSET(CNetworkBase, replay_lock, 0xdc);
TH123_OFFSET(CNetworkBase, inputs, 0xf8);
TH123_OFFSET(CNetworkBase, players, 0x1f0);
TH123_OFFSET(CNetworkBase, local_player, 0x200);
TH123_OFFSET(CNetworkBase, source_input, 0x204);
TH123_OFFSET(CNetworkBase, selected_input, 0x208);
TH123_OFFSET(CNetworkBase, setup, 0x20c);
TH123_OFFSET(CNetworkBase, setup_lock, 0x260);
TH123_OFFSET(CNetworkBase, name_textures, 0x27c);
TH123_OFFSET(CNetworkBase, name_sprites, 0x284);
TH123_OFFSET(CNetworkBase, host_ready, 0x3ac);
TH123_OFFSET(CNetworkBase, submitted, 0x3ae);
TH123_OFFSET(CNetworkBase, allow_spectators, 0x3b0);
TH123_OFFSET(CNetworkBase, reply, 0x3b4);
TH123_OFFSET(CNetworkBase, standalone, 0x3b8);
TH123_OFFSET(CNetworkBase, session, 0x3bc);
TH123_OFFSET(CNetworkBase, replay, 0x6bc);
TH123_OFFSET(CNetworkBase, replay_id, 0x6c0);
TH123_OFFSET(CNetworkBase, replay_offset, 0x6c4);
TH123_OFFSET(CNetworkBase, replay_length, 0x6c8);
TH123_OFFSET(CNetworkBase, catchup_frames, 0x6cc);
TH123_OFFSET(CNetworkBase, recorded_inputs, 0x6d0);
