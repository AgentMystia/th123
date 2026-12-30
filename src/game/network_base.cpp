#include "game/network_display.h"
#include "io/game_config.h"

NetworkPlayerInput::NetworkPlayerInput() {
    manager.playback = true;
    manager.input = 0;
    pending.clear();
}

CNetworkBase::CNetworkBase() {
    host_ready = false;
    reply = 0;
    setup.players[0].controller = &players[0];
    setup.players[1].controller = &players[1];
    setup.players[0].player_index = 0;
    setup.players[1].player_index = 1;
    name_textures[0] = 0;
    name_textures[1] = 0;
    standalone = IsStandalone();
}

CNetworkBase::~CNetworkBase() {}

void CNetworkBase::Reset() {
    state_lock.Enter();
    replay_lock.Enter();
    selected_input->Clear();
    inputs[0].Reset();
    inputs[1].Reset();
    unknown_083 = false;
    unknown_082 = false;
    unknown_084 = 0;
    unknown_088 = 0;
    unknown_08c = 0;
    unknown_07c[0] = 0;
    unknown_07c[1] = 0;
    input_packet.frame = 0;
    input_packet.inputs.clear();
    received_deck = false;
    unknown_3ae = false;
    setup_ready = false;
    replay_lock.Leave();
    state_lock.Leave();
}
