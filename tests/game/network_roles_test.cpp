#include "game/network_roles.h"
#include "game/state.h"
#include "io/game_config.h"
#include "../support/profile_graphics.h"

#include <assert.h>
#include <string.h>

// Exercise the actual role vtables without creating sockets or worker threads.
static INetworkUDPEventProc* installed;
static int listener_changes;
static bool expired;
static int closed;
static int queued;
static int requested;

void SessionResources::SetListener(INetworkUDPEventProc* value) {
    listener = installed = value;
    ++listener_changes;
}

bool SessionResources::PeerExpired(unsigned int index) {
    assert(index == 0 && this == &g_Network->session);
    return expired;
}

void SessionResources::ClosePeer(unsigned int index) {
    assert(index == 0 && expired && this == &g_Network->session);
    ++closed;
}

void SessionResources::QueueMessage(const unsigned char* data, unsigned int size,
                                    unsigned int interval, unsigned int* serial) {
    assert(this == &g_Network->session && data == message);
    if (data[0] == 11) {
        assert(!serial && interval == 32 && size == 6);
        CDPP_REQ_REPLAY packet;
        packet.Read(data);
        assert(packet.offset == g_Network->unknown_6c4);
        assert(packet.complete == static_cast<unsigned char>(g_Network->unknown_6c0));
        ++requested;
    } else {
        assert(data[0] == 3 && size == 9 && interval == 80);
        assert(g_Network->state_lock.section.RecursionCount == 1);
        assert(serial == &g_Network->input_packet.serial);
        assert(data[5] == 7 && data[6] == 1 && data[7] == 0x34 && data[8] == 0x12);
        ++queued;
    }
}

// Selection and frame processing are separate virtual slots, unused in this test.
void CNetworkServer::SubmitSetup(MatchSetup*) { assert(false); }
bool CNetworkServer::ReadSetup(MatchSetup*) { assert(false); return false; }
void CNetworkServer::Unknown10() { assert(false); }
void CNetworkServer::FinishSelection() { assert(false); }
void CNetworkServer::Unknown18(const void*) { assert(false); }
void CNetworkServer::PollInputs() { assert(false); }
void CNetworkServer::Unknown20(const void*) { assert(false); }
bool CNetworkServer::AdvanceFrame() { assert(false); return false; }
bool CNetworkServer::EnterScene(int) { assert(false); return false; }
void CNetworkServer::SetDelay(int) { assert(false); }
bool CNetworkServer::SetupReady() { assert(false); return false; }
void CNetworkServer::PeerMessage(unsigned int, const unsigned char*, unsigned int) { assert(false); }
int CNetworkServer::Admission(unsigned int, int*, const SessionRequest*, unsigned int,
                              const SessionIdentity**, unsigned short*) { assert(false); return 0; }

void CNetworkClient::SubmitSetup(MatchSetup*) { assert(false); }
bool CNetworkClient::ReadSetup(MatchSetup*) { assert(false); return false; }
void CNetworkClient::Unknown10() { assert(false); }
void CNetworkClient::FinishSelection() { assert(false); }
void CNetworkClient::Unknown18(const void*) { assert(false); }
void CNetworkClient::PollInputs() { assert(false); }
void CNetworkClient::Unknown20(const void*) { assert(false); }
bool CNetworkClient::AdvanceFrame() { assert(false); return false; }
bool CNetworkClient::EnterScene(int) { assert(false); return false; }
void CNetworkClient::SetDelay(int) { assert(false); }
void CNetworkClient::Receive(const unsigned char*, unsigned int) { assert(false); }
void CNetworkClient::PeerMessage(unsigned int, const unsigned char*, unsigned int) { assert(false); }

static void TestPackets() {
    unsigned char data[256];
    CDPP_SCENE scene;
    scene.scene = -1;
    assert(!scene.serial && scene.Write(data) == 2 && data[0] == 1 && data[1] == 255);
    data[1] = 4;
    scene.Read(data);
    assert(scene.scene == 4);

    CDPP_INPUT input, copy;
    input.frame = 0x1234567;
    input.scene = -1;
    for (unsigned int count = 0; count <= 100; ++count) {
        memset(data, 0xee, sizeof data);
        unsigned int bytes = input.Write(data);
        assert(bytes == 7 + (count == 100 ? 0 : 2 * count));
        assert(data[0] == 3 && data[1] == 0x67 && data[4] == 1 && data[5] == 255);
        assert(data[6] == count && data[bytes] == 0xee);
        copy.Read(data);
        assert(copy.frame == input.frame && copy.scene == input.scene);
        if (count == 100)
            assert(copy.inputs.empty());
        else
            assert(copy.inputs == input.inputs);
        input.inputs.push_back(static_cast<unsigned short>(0x4000 + count));
    }
}

static void TestReset(CNetworkBase& role) {
    assert(!role.host_ready && !role.reply);
    assert(role.standalone == static_cast<int>(IsStandalone()));
    CInputManager input;
    role.selected_input = &input;
    input.held.horizontal = 7;
    role.input_packet.frame = 42;
    role.input_packet.inputs.push_back(2);
    role.received_deck = role.setup_ready = true;
    for (int i = 0; i < 2; ++i) {
        assert(role.setup.players[i].player_index == i);
        assert(role.setup.players[i].controller == &role.players[i]);
        NetworkPlayerInput& side = role.inputs[i];
        assert(side.pending.empty() && side.manager.playback && !side.manager.input);
        side.pending.push_back(0x4321);
        side.manager.held.buttons[2] = 3;
    }
    role.Reset();
    assert(!input.held.horizontal && !role.setup_ready && !role.received_deck);
    assert(!role.input_packet.frame && role.input_packet.inputs.empty());
    for (int i = 0; i < 2; ++i)
        assert(role.inputs[i].pending.empty() && !role.inputs[i].manager.held.buttons[2]);
    assert(!role.state_lock.section.RecursionCount && !role.replay_lock.section.RecursionCount);
    role.selected_input = 0;
}

static void TestHost() {
    SetStandalone(true);
    CNetworkBase* role = CreateHost();
    assert(role && role == CurrentNetwork() && role->session.listener == installed);
    CNetworkServer* host = static_cast<CNetworkServer*>(role);
    assert(installed == static_cast<INetworkUDPEventProc*>(host) && listener_changes == 1);
    TestReset(*role);
    assert(role->FrameValue() == 2 && !host->unknown_6e8 && !host->unknown_6ec && !host->unknown_6f0);
    role->server_scene.scene = 4;
    role->SetScene(255);
    assert(role->PeerScene() == -1 && role->client_scene.scene == -1 && role->server_scene.scene == 4);
    assert(!role->Disconnected() && !closed);
    expired = true;
    assert(role->Disconnected() && closed == 1);
    delete role;
    assert(!installed && listener_changes == 2);
    g_Network = 0;
}

static void TestClient() {
    SetStandalone(false);
    CNetworkBase* role = CreateClient();
    CNetworkClient* client = static_cast<CNetworkClient*>(role);
    assert(role && role == g_Network && !client->unknown_6ec);
    assert(installed == static_cast<INetworkUDPEventProc*>(client) && listener_changes == 3);
    TestReset(*role);
    role->client_scene.scene = 2;
    role->SetScene(7);
    role->delay[1] = -4;
    assert(role->PeerScene() == 7 && role->client_scene.scene == 2 && role->FrameValue() == -4);
    for (int status = 0; status <= 5; ++status) {
        role->session.status = status;
        assert(role->Disconnected() == (status == 1 || status >= 4));
    }

    SessionIdentity info = {{"host", "guest"}, 1};
    installed->Accepted(0x11, &info, sizeof info);
    assert(role->reply == 0x11 && client->spectator == 1 && role->allow_spectators);
    assert(role->session.unknown_11c == 4 && role->standalone == 1);
    assert(!memcmp(&role->identity, &info, sizeof info));
    SessionRequest request = {};
    const SessionIdentity* answer = 0;
    unsigned short length = 0;
    int flags = -1;
    assert(!installed->Admission(0, &flags, &request, sizeof request, &answer, &length));
    assert(answer == &role->identity && length == sizeof info && flags == 0x11);
    request.playing = true;
    assert(installed->Admission(0, &flags, &request, sizeof request, &answer, &length) == 9);
    assert(flags == 1);
    installed->Accepted(0, &info, sizeof info);
    assert(!client->spectator && !role->allow_spectators);
    request.playing = false;
    assert(installed->Admission(0, &flags, &request, sizeof request, &answer, &length) == 9);
    assert(!flags);
    installed->Rejected(6);
    assert(role->reply == 6);

    role->input_packet.scene = 7;
    role->input_packet.inputs.push_back(0x1234);
    assert(!role->SetupReady() && queued == 1);
    role->setup_ready = true;
    assert(role->SetupReady() && queued == 1);
    assert(!role->state_lock.section.RecursionCount);
    for (int frame = 1; frame <= 12; ++frame) {
        role->unknown_6c4 = frame * 5;
        role->unknown_6c0 = frame >= 8;
        role->PollWatch();
        assert(requested == frame / 4);
    }
    INetworkUDPEventProc* during_play = installed;
    delete role;
    assert(installed == during_play && listener_changes == 4);
    g_Network = 0;
}

int main() {
    TestPackets();
    TestHost();
    TestClient();
    return 0;
}
