#include "game/network_roles.h"

__declspec(noinline) void CNetworkBase::SendUntracked(IPacket& packet, unsigned int interval) {
    Queue(packet, interval, false);
}

__declspec(noinline) void CNetworkBase::SendTracked(IPacket& packet, unsigned int interval) {
    Queue(packet, interval, true);
}

__declspec(noinline) void CNetworkBase::SendTrackedPeer(unsigned int peer, IPacket& packet,
                                                       unsigned int interval) {
    QueuePeer(packet, interval, true, peer);
}

void CNetworkClient::Receive(const unsigned char* data, unsigned int) {
    switch (data[0]) {
    case 1:
        state_lock.Enter();
        server_scene.Read(data);
        if (server_scene.scene == client_scene.scene) {
            CDPP_SCENE_ACK ack;
            ack.scene = client_scene.scene;
            SendTracked(ack, 80);
        }
        state_lock.Leave();
        break;
    case 2:
        state_lock.Enter();
        server_scene.Read(data);
        state_lock.Leave();
        break;
    case 3: {
        CDPP_INPUT packet;
        packet.Read(data);
        ReceiveInputs(&packet);
        break;
    }
    case 8: {
        CDPP_TERMINATE packet;
        SendUntracked(packet, 80);
        state_lock.Enter();
        setup_ready = true;
        state_lock.Leave();
        break;
    }
    case 4: {
        CDPP_ACK_INFO packet;
        packet.Read(data);
        ReceiveSetup(&packet);
        break;
    }
    case 5:
        SendSetup();
        break;
    case 9:
    case 10: {
        CDPP_REPLAY packet;
        packet.Read(data);
        ReceiveReplay(&packet);
        break;
    }
    }
}

void CNetworkServer::PeerMessage(unsigned int peer, const unsigned char* data, unsigned int) {
    if (peer > 0) {
        if (data[0] == 11) {
            CDPP_REQ_REPLAY request;
            request.Read(data);
            SendReplay(peer, &request);
        }
        return;
    }

    switch (data[0]) {
    case 1:
        state_lock.Enter();
        client_scene.Read(data);
        if (server_scene.scene == client_scene.scene) {
            CDPP_SCENE_ACK ack;
            ack.scene = server_scene.scene;
            SendTrackedPeer(0, ack, 80);
        }
        state_lock.Leave();
        break;
    case 2:
        state_lock.Enter();
        client_scene.Read(data);
        state_lock.Leave();
        break;
    case 3: {
        CDPP_INPUT packet;
        packet.Read(data);
        ReceiveInputs(&packet);
        break;
    }
    case 8:
        state_lock.Enter();
        setup_ready = true;
        state_lock.Leave();
        break;
    case 4: {
        CDPP_ACK_INFO packet;
        packet.Read(data);
        ReceiveSetup(&packet);
        break;
    }
    case 5:
        SendSetup();
        break;
    case 7: {
        CDPP_DELAY packet;
        packet.Read(data);
        state_lock.Enter();
        delay[1] = packet.frames;
        state_lock.Leave();
        break;
    }
    }
}
