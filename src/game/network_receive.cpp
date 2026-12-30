#include "game/network_roles.h"

void CNetworkClient::PeerMessage(unsigned int peer, const unsigned char* data, unsigned int) {
    if (*data == 11) {
        CDPP_REQ_REPLAY packet;
        packet.Read(data);
        SendReplay(peer, &packet);
    }
}

void CNetworkServer::ReceiveInputs(CDPP_INPUT* packet) {
    state_lock.Enter();
    if (packet->frame <= input_packet.frame && packet->scene == server_scene.scene) {
        if (!packet->inputs.empty())
            buttons[1] = packet->inputs[0];
        else
            buttons[1] = 0;
        if (acknowledged_frame < packet->frame)
            acknowledged_frame = packet->frame;
    }
    state_lock.Leave();
}

void CNetworkClient::ReceiveInputs(CDPP_INPUT* packet) {
    state_lock.Enter();
    if (packet->frame > input_packet.frame && packet->scene == client_scene.scene) {
        unsigned int count = (packet->frame - input_packet.frame) * 2;
        if (count <= packet->inputs.size()) {
            input_packet.frame = packet->frame;
            while (count) {
                replay_lock.Enter();
                inputs[1].Append(packet->inputs[--count]);
                inputs[0].Append(packet->inputs[--count]);
                replay_lock.Leave();
            }
        }
    }
    state_lock.Leave();
}

int CNetworkServer::Admission(unsigned int peer, int* flags, const SessionRequest* request,
                              unsigned int, const SessionIdentity** info, unsigned short* length) {
    if (peer > 0) {
        if (request->playing) {
            *flags = -1;
            return 9;
        }
        if (!allow_spectators) {
            *flags = 0;
            return 9;
        }
        if (!host_ready) {
            *flags = 1;
            return 9;
        }
        *flags = 17;
    } else {
        if (host_ready) {
            *flags = -1;
            return 9;
        }
        if (!request->playing) {
            *flags = allow_spectators ? 1 : 0;
            return 9;
        }
        if (request->name_length >= sizeof identity.names[1] ||
            static_cast<signed char>(request->name_length) <= 0) {
            *flags = -1;
            return 9;
        }
        strncpy_s(identity.names[1], sizeof identity.names[1], request->name,
                  static_cast<signed char>(request->name_length));
        host_ready = true;
        *flags = allow_spectators ? 16 : 0;
    }
    identity.standalone = standalone;
    *info = &identity;
    *length = sizeof identity;
    return 0;
}
