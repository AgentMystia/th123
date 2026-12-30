#include "game/network_roles.h"
#include "io/game_config.h"
#include "replay/replay.h"

bool CNetworkClient::Disconnected() {
    int status = session.Status();
    if (!status)
        return false;
    if (status == 2)
        return false;
    if (status == 3)
        return false;
    return true;
}

bool CNetworkClient::SetupReady() {
    state_lock.Enter();
    bool ready = setup_ready;
    state_lock.Leave();
    if (ready)
        return true;
    state_lock.Enter();
    Queue(input_packet, 80, true);
    state_lock.Leave();
    return false;
}

void CNetworkClient::Accepted(int flags, const SessionIdentity* data, unsigned int) {
    reply = flags;
    if (flags & 1) {
        spectator = 1;
        session.unknown_11c = 4;
    } else {
        spectator = 0;
    }
    allow_spectators = (flags & 0x10u) > 0;
    identity = *data;
    standalone = identity.standalone;
}

void CNetworkClient::Rejected(int reason) {
    reply = reason;
}

int CNetworkClient::Admission(unsigned int, int* flags, const SessionRequest* request,
                              unsigned int, const SessionIdentity** info, unsigned short* length) {
    if (request->playing) {
        *flags = allow_spectators;
        return 9;
    }
    if (!allow_spectators) {
        *flags = 0;
        return 9;
    }
    *flags = 0x11;
    *info = &identity;
    *length = sizeof identity;
    return 0;
}

void CNetworkClient::SubmitSetup(MatchSetup* match) {
    setup_lock.Enter();
    setup.players[1].controller->control_option = local_player->control_option;
    for (int i = 0; i < 2; ++i)
        setup.players[i].control_mode = match->players[i].control_mode;
    submitted = true;
    setup_lock.Leave();
}

void CNetworkClient::FinishSelection() {
    CDPP_REQ_INFO packet;
    Queue(packet, 80, false);
}

void CNetworkClient::SetDelay(int frames) {
    delay[1] = static_cast<signed char>(frames);
    CDPP_DELAY packet;
    packet.frames = delay[1];
    Queue(packet, 0, false);
}

bool CNetworkClient::EnterScene(int scene) {
    state_lock.Enter();
    client_scene.scene = static_cast<signed char>(scene);
    if (server_scene.scene != client_scene.scene) {
        Queue(client_scene, 80, true);
        state_lock.Leave();
        return false;
    }
    if (input_packet.scene != client_scene.scene) {
        Reset();
        input_packet.scene = client_scene.scene;
    }
    state_lock.Leave();

    replay_lock.Enter();
    const unsigned int count = inputs[0].pending.size();
    replay_lock.Leave();
    if (!count) {
        PollInputs();
        return false;
    }
    return true;
}

void CNetworkClient::PollInputs() {
    state_lock.Enter();
    if (!input_packet.inputs.empty()) {
        const unsigned int value = static_cast<CInputManagerEx*>(selected_input)->output;
        unsigned short& sample = input_packet.inputs[0];
        sample = static_cast<unsigned short>(value & 0x3ff);
    } else
        input_packet.inputs.push_back(static_cast<unsigned short>(SampleButtons()));
    Queue(input_packet, 80, true);
    state_lock.Leave();
}

bool CNetworkClient::AdvanceFrame() {
    // The correction window spans resets, including a change of scene.
    static int frames;
    if (wait_frames) {
        --wait_frames;
        return false;
    }

    if (spectator == 1) {
        replay_lock.Enter();
        const unsigned int recorded = recorded_inputs.size();
        replay_lock.Leave();
        // The spectator path queries the configuration even without using the result.
        GetGameConfig();
        if (replay_length > 0 && recorded - replay->InputCount() + 30 >= replay_length)
            SetScene(3);

        const unsigned int remaining = replay->InputCount();
        if (remaining > 2) {
            if (burst_frames) {
                if (remaining > 64) {
                    catchup_frames = 30;
                    return true;
                }
                if (remaining < 4) {
                    ++wait_frames;
                    catchup_frames = 0;
                    burst_frames = 0;
                    return false;
                }
                if (catchup_frames) {
                    --catchup_frames;
                    return true;
                }
            } else {
                burst_frames = 1;
                return true;
            }
        } else if (!burst_frames) {
            wait_frames = 4;
            burst_frames = 0;
            return false;
        }
        burst_frames = 0;
        return false;
    }

    replay_lock.Enter();
    const int count = inputs[0].pending.size();
    replay_lock.Leave();
    // Take references for the 60-frame sample and reset below.
    int& gained = extra_frames;
    int& lost = missed_frames;
    if (count) {
        if (burst_frames) {
            if (count >= delay[1] + 1) {
                ++extra_frames;
                if (burst_frames > 1) {
                    burst_frames = 0;
                    return false;
                }
            } else {
                burst_frames = 0;
                if (count < delay[1]) {
                    ++missed_frames;
                    ++wait_frames;
                }
                return false;
            }
        }
        replay_lock.Enter();
        inputs[0].Advance();
        inputs[1].Advance();
        replay_lock.Leave();
        ++burst_frames;
        if (++frames == 60) {
            frame_corrections = lost + gained;
            lost = 0;
            gained = 0;
            frames = 0;
        }
        return true;
    }
    if (!burst_frames) {
        wait_frames = delay[1];
        ++missed_frames;
    }
    burst_frames = 0;
    return false;
}

bool CNetworkClient::ReadSetup(MatchSetup* match) {
    setup_lock.Enter();
    const bool ready = received_deck;
    setup_lock.Leave();
    if (ready) {
        replay_lock.Enter();
        recorded_inputs.clear();
        replay_offset = 0;
        replay_length = 0;
        if (!spectator && ++replay_id == 0)
            replay_id = 1;
        replay_lock.Leave();

        setup_lock.Enter();
        CopySetup(*match);
        if (spectator)
            SetScene(5);
        setup_lock.Leave();
        return true;
    }
    return false;
}
