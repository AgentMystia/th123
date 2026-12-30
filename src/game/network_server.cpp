#include "game/network_roles.h"

bool CNetworkServer::Disconnected() {
    if (session.PeerExpired(0)) {
        session.ClosePeer(0);
        return true;
    }
    return false;
}

static __forceinline void CopyChoice(PlayerInfo& dest, const PlayerInfo& source) {
    dest.character = source.character;
    dest.palette = source.palette;
    dest.deck_slot = source.deck_slot;
    dest.control_mode = source.control_mode;
}

void CNetworkServer::SubmitSetup(MatchSetup* match) {
    setup_lock.Enter();
    setup.players[0].deck = match->players[0].deck;
    setup.players[0].controller->control_option = local_player->control_option;
    CopyChoice(setup.players[0], match->players[0]);
    CopyChoice(setup.players[1], match->players[1]);
    setup.stage = match->stage;
    setup.music = match->music;
    setup.seed = match->seed;
    submitted = true;
    setup_lock.Leave();
}

void CNetworkServer::FinishSelection() {
    CDPP_REQ_INFO packet;
    QueuePeer(packet, 32, false);
}

void CNetworkServer::SetDelay(int) {
    const unsigned int lag = input_packet.frame - acknowledged_frame;
    if (lag < 10 && input_packet.frame > 0) {
        ++delay_samples;
        delay_total += lag;
        if (delay_samples > 0 && delay_samples < 20000) {
            const signed char average = static_cast<signed char>(delay[1] + delay_total / delay_samples);
            delay[0] = min(10, max(average, delay[1]));
        } else if (delay_samples > 20000) {
            delay_samples = 0;
            delay_total = 0;
        }
    }
}

bool CNetworkServer::EnterScene(int scene) {
    state_lock.Enter();
    server_scene.scene = static_cast<signed char>(scene);
    if (server_scene.scene != client_scene.scene) {
        QueuePeer(server_scene, 80, true);
        state_lock.Leave();
        return false;
    }
    if (input_packet.scene != server_scene.scene) {
        Reset();
        input_packet.scene = server_scene.scene;
    }
    state_lock.Leave();

    replay_lock.Enter();
    const unsigned int count = inputs[0].pending.size();
    replay_lock.Leave();
    if (count < static_cast<unsigned int>(delay[0])) {
        PollInputs();
        return false;
    }
    return true;
}

bool CNetworkServer::SetupReady() {
    state_lock.Enter();
    if (input_packet.frame != acknowledged_frame) {
        QueuePeer(input_packet, 80, true);
        state_lock.Leave();
        return false;
    }
    CDPP_TERMINATE packet;
    QueuePeer(packet, 80, true);
    const bool ready = setup_ready;
    state_lock.Leave();
    return ready;
}

bool CNetworkServer::AdvanceFrame() {
    replay_lock.Enter();
    if (inputs[0].pending.size() > static_cast<unsigned int>(delay[0])) {
        inputs[0].Advance();
        inputs[1].Advance();
        replay_lock.Leave();
        return true;
    }
    replay_lock.Leave();
    return false;
}

void CNetworkServer::PollInputs() {
    state_lock.Enter();
    const unsigned int window = delay[0] + 3;
    if (input_packet.frame - acknowledged_frame > window) {
        QueuePeer(input_packet, 80, true);
    } else {
        buttons[0] = static_cast<unsigned short>(SampleButtons());
        const unsigned short first = buttons[0];
        const unsigned short second = buttons[1];
        ++input_packet.frame;
        input_packet.inputs.push_front(second);
        input_packet.inputs.push_front(first);
        // The wire format starts with the current pair and works backwards.
        while (input_packet.inputs.size() > (input_packet.frame - acknowledged_frame) * 2) {
            input_packet.inputs.pop_back();
            input_packet.inputs.pop_back();
        }
        QueuePeer(input_packet, 80, true);
        SetDelay(0);

        replay_lock.Enter();
        inputs[0].Append(first);
        inputs[1].Append(second);
        replay_lock.Leave();
    }
    state_lock.Leave();
}

bool CNetworkServer::ReadSetup(MatchSetup* match) {
    setup_lock.Enter();
    const bool ready = received_deck;
    setup_lock.Leave();
    if (ready) {
        replay_lock.Enter();
        if (++replay_id == 0)
            replay_id = 1;
        recorded_inputs.clear();
        replay_lock.Leave();

        setup_lock.Enter();
        CopySetup(*match);
        setup_lock.Leave();
        return true;
    }
    return false;
}
