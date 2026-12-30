#include "game/network_roles.h"

CNetworkServer::CNetworkServer() {
    session.SetListener(this);
}

CNetworkServer::~CNetworkServer() {
    session.SetListener(0);
}

void CNetworkServer::Reset() {
    state_lock.Enter();
    CNetworkBase::Reset();
    delay[0] = 2;
    delay_samples = 0;
    delay_total = 0;
    acknowledged_frame = 0;
    state_lock.Leave();
}

void CNetworkServer::SetScene(int scene) {
    client_scene.scene = static_cast<signed char>(scene);
}

int CNetworkServer::PeerScene() {
    return client_scene.scene;
}

signed char CNetworkServer::FrameValue() {
    return delay[0];
}

CNetworkClient::CNetworkClient() {
    session.SetListener(this);
    unknown_6ec = false;
}

CNetworkClient::~CNetworkClient() {
    // The client installs its own callback again during teardown.
    session.SetListener(this);
}

void CNetworkClient::SetScene(int scene) {
    server_scene.scene = static_cast<signed char>(scene);
}

int CNetworkClient::PeerScene() {
    return server_scene.scene;
}

signed char CNetworkClient::FrameValue() {
    return delay[1];
}
