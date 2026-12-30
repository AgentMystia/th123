#include "game/network_roles.h"
#include "game/state.h"
#include "input/profile.h"
#include "input/controls.h"
#include "io/game_config.h"
#include "replay/replay.h"
#include "../support/profile_graphics.h"

#include <assert.h>
#include <string.h>

// These callbacks copy an existing deck and record inputs. They should
// neither read a default deck from disk nor poll the replay controls.
CardDeck* PlayerProfile::LoadDefaultDeck(CardDeck*, int) { assert(false); return 0; }
bool KeyPressed(unsigned char, bool, bool, bool) { assert(false); return false; }
void SetKeyHeld(unsigned char, unsigned char) { assert(false); }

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

static int peer_queued;
static unsigned int last_size;

// A callback may synchronously serialize a reply while its role lock is held.
static bool dispatching;
static unsigned int replies;
static unsigned int reply_peer;
static bool reply_tracked;
static unsigned int reply_interval;

static void CheckMessage(const unsigned char* data, unsigned int size, unsigned int interval,
                         unsigned int* serial, bool host) {
    CNetworkBase& role = *g_Network;
    assert(data == role.session.message);
    last_size = size;
    if (dispatching) {
        assert(size > 0 && size <= sizeof role.session.message);
        assert(!serial || !*serial);
        reply_tracked = serial != 0;
        reply_interval = interval;
        if (*data == 2)
            assert(role.state_lock.section.RecursionCount == 1);
        if (*data == 4)
            assert(role.setup_lock.section.RecursionCount == 1);
        if (*data == 9)
            assert(!role.replay_lock.section.RecursionCount);
        ++replies;
        return;
    }
    switch (data[0]) {
    case 1: {
        const CDPP_SCENE& scene = host ? role.server_scene : role.client_scene;
        assert(size == 2 && interval == 80 && serial == &scene.serial.value);
        assert(role.state_lock.section.RecursionCount == 1);
        assert(static_cast<signed char>(data[1]) == scene.scene);
        break;
    }
    case 3: {
        assert(interval == 80 && serial == &role.input_packet.serial.value);
        assert(role.state_lock.section.RecursionCount == 1);
        CDPP_INPUT input;
        input.Read(data);
        assert(input.frame == role.input_packet.frame && input.scene == role.input_packet.scene);
        assert(input.inputs == role.input_packet.inputs && size == 7 + 2 * input.inputs.size());
        if (!host)
            ++queued;
        break;
    }
    case 5:
        assert(!serial && interval == (host ? 32u : 80u) && size == 1);
        break;
    case 7:
        assert(!host && !serial && !interval && size == 2);
        assert(static_cast<signed char>(data[1]) == role.delay[1]);
        break;
    case 8:
        assert(host && serial && !*serial && interval == 80 && size == 1);
        break;
    case 11: {
        assert(!host && !serial && interval == 32 && size == 6);
        CDPP_REQ_REPLAY packet;
        packet.Read(data);
        assert(packet.offset == role.replay_offset);
        assert(packet.replay_id == role.replay_id);
        ++requested;
        break;
    }
    default:
        assert(false);
    }
}

void SessionResources::QueueMessage(const unsigned char* data, unsigned int size,
                                    unsigned int interval, unsigned int* serial) {
    assert(this == &g_Network->session);
    CheckMessage(data, size, interval, serial, false);
}

void SessionResources::QueuePeerMessage(unsigned int peer, const unsigned char* data,
                                        unsigned int size, unsigned int interval, unsigned int* serial) {
    assert(this == &g_Network->session && (dispatching || !peer));
    reply_peer = peer;
    CheckMessage(data, size, interval, serial, true);
    ++peer_queued;
}

#include "network_callback_checks.h"

static void TestPackets() {
    unsigned char data[256];
    CDPP_SCENE scene;
    scene.scene = -1;
    assert(!scene.serial && scene.Write(data) == 2 && data[0] == 1 && data[1] == 255);
    data[1] = 4;
    scene.Read(data);
    assert(scene.scene == 4);

    CDPP_DELAY delay;
    delay.frames = -3;
    assert(!delay.serial && delay.Write(data) == 2 && data[0] == 7 && data[1] == 253);
    data[1] = 8;
    delay.Read(data);
    assert(delay.frames == 8);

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

static void TestSubmission(CNetworkBase& role, int side) {
    BattleController controller = {0, 5};
    role.local_player = &controller;
    MatchSetup selection;
    selection.stage = 4;
    selection.music = 7;
    selection.seed = 0x76543210;
    role.setup.stage = -1;
    for (int i = 0; i < 2; ++i) {
        PlayerInfo& choice = selection.players[i];
        choice.character = 8 + i;
        choice.palette = static_cast<char>(i + 3);
        choice.control_mode = static_cast<char>(1 - i);
        choice.deck_slot = static_cast<signed char>(i + 1);
        choice.deck.push_back(static_cast<short>(101 + i));
        role.setup.players[i].character = 0;
        role.players[i].control_option = 0;
    }
    assert(!role.submitted);
    role.SubmitSetup(&selection);
    assert(role.submitted && !role.setup_lock.section.RecursionCount);
    assert(role.players[side].control_option == 5 && !role.players[1 - side].control_option);
    assert(role.setup.players[0].control_mode == 1 && !role.setup.players[1].control_mode);
    assert(role.setup.players[1].deck.empty());
    if (!side) {
        selection.players[0].deck.clear();
        assert(role.setup.players[0].deck.front() == 101);
        assert(role.setup.players[1].character == 9 && role.setup.players[1].palette == 4);
        assert(role.setup.players[1].deck_slot == 2 && role.setup.players[0].deck_slot == 1);
        assert(role.setup.stage == 4 && role.setup.music == 7 && role.setup.seed == selection.seed);
    } else {
        assert(role.setup.stage == -1 && role.setup.players[0].deck.empty());
        assert(!role.setup.players[0].character && !role.setup.players[1].character);
    }
    role.FinishSelection();
    assert(role.session.message[0] == 5);
    role.local_player = 0;
}

static void TestReadSetup(CNetworkBase& role, bool host) {
    MatchSetup match;
    match.difficulty = 9;
    match.stage = -1;
    role.replay_id = 255;
    role.replay_offset = 10;
    role.replay_length = 42;
    role.recorded_inputs.push_back(19);
    assert(!role.ReadSetup(&match) && match.stage == -1 && role.replay_id == 255);
    assert(role.recorded_inputs.size() == 1);
    role.setup.seed = 81;
    role.setup.stage = 6;
    role.setup.music = 4;
    for (int i = 0; i < 2; ++i) {
        role.setup.players[i].palette = static_cast<char>(i);
        role.setup.players[i].deck_slot = -1;
        role.setup.players[i].deck.push_back(8);
    }
    role.received_deck = true;
    assert(role.ReadSetup(&match) && !role.received_deck && role.replay_id == 1);
    assert(match.difficulty == 9 && match.stage == 6 && match.music == 4 && match.seed == 81);
    assert(match.players[1].controller == &role.players[1]);
    role.setup.players[1].deck.clear();
    assert(match.players[1].deck.size() == 1 && match.players[1].deck.front() == 8);
    assert(role.recorded_inputs.empty());
    assert(role.replay_offset == (host ? 10 : 0) && role.replay_length == (host ? 42u : 0u));
    role.received_deck = true;
    assert(role.ReadSetup(&match) && role.replay_id == 2);
    assert(!role.setup_lock.section.RecursionCount && !role.replay_lock.section.RecursionCount);
}

static void TestHostFrames(CNetworkServer& host) {
    CInputManagerEx source;
    source.output = 0xfa56;
    host.selected_input = &source;
    host.delay[1] = 1;
    host.input_packet.scene = -1;
    host.SetScene(0);
    assert(!host.EnterScene(4) && host.session.message[0] == 1 && host.input_packet.scene == -1);
    host.SetScene(4);
    assert(!host.EnterScene(4) && host.input_packet.scene == 4 && !host.submitted);
    assert(host.input_packet.frame == 1 && host.delay_samples == 1 && host.delay[0] == 2);
    assert(host.input_packet.inputs[0] == 0x256 && !host.input_packet.inputs[1]);
    assert(!host.AdvanceFrame());
    host.buttons[1] = 3;
    source.output = 0x444;
    assert(!host.EnterScene(4) && host.input_packet.frame == 2);
    assert(host.EnterScene(4) && !host.AdvanceFrame());
    assert(host.input_packet.inputs[0] == 0x44 && host.input_packet.inputs[1] == 3);
    assert(host.input_packet.inputs[2] == 0x256 && host.input_packet.inputs.size() == 4);
    host.acknowledged_frame = 2;
    host.PollInputs();
    assert(last_size == 11 && host.input_packet.inputs.size() == 2);
    assert(host.AdvanceFrame() && !host.AdvanceFrame());
    assert(host.inputs[0].manager.input == 0x256 && !host.inputs[1].manager.input);
    assert(!host.SetupReady() && host.session.message[0] == 3);
    host.acknowledged_frame = host.input_packet.frame;
    assert(!host.SetupReady() && host.session.message[0] == 8);
    host.setup_ready = true;
    assert(host.SetupReady() && host.session.message[0] == 8);

    host.input_packet.frame += host.delay[0] + 4;
    unsigned int frame = host.input_packet.frame;
    int sends = peer_queued;
    host.PollInputs();
    assert(peer_queued == sends + 1 && host.input_packet.frame == frame);
    assert(host.inputs[0].pending.size() == 2 && host.inputs[1].pending.size() == 2);
    host.Reset();
    host.SetDelay(3);
    assert(!host.delay_samples);
    host.input_packet.frame = 10;
    host.SetDelay(3);
    assert(!host.delay_samples);
    host.input_packet.frame = 9;
    host.delay[1] = 3;
    host.SetDelay(0);
    assert(host.delay[0] == 10 && host.delay_samples == 1 && host.delay_total == 9);
    host.delay_samples = 19999;
    host.SetDelay(0);
    assert(host.delay_samples == 20000 && host.delay_total == 18 && host.delay[0] == 10);
    host.SetDelay(0);
    assert(!host.delay_samples && !host.delay_total && host.delay[0] == 10);
    assert(!host.state_lock.section.RecursionCount && !host.replay_lock.section.RecursionCount);
    host.selected_input = 0;
}

static void TestClientFrames(CNetworkClient& client) {
    CInputManagerEx source;
    source.output = 0xfb45;
    client.selected_input = &source;
    client.SetDelay(2);
    assert(client.FrameValue() == 2 && client.session.message[0] == 7);
    client.SetScene(2);
    assert(!client.EnterScene(6) && client.session.message[0] == 1 && client.submitted);
    client.SetScene(6);
    assert(!client.EnterScene(6) && !client.submitted && client.input_packet.scene == 6);
    assert(client.input_packet.inputs[0] == 0x345);
    source.output = 0x1111;
    client.PollInputs();
    assert(client.input_packet.inputs.size() == 1 && client.input_packet.inputs[0] == 0x111);
    assert(!client.AdvanceFrame() && client.missed_frames == 1 && client.wait_frames == 2);
    for (int i = 0; i < 4; ++i) {
        client.inputs[0].Append(static_cast<unsigned short>(i + 1));
        client.inputs[1].Append(static_cast<unsigned short>(i + 101));
    }
    assert(client.EnterScene(6));
    assert(!client.AdvanceFrame() && !client.AdvanceFrame() && !client.wait_frames);
    assert(client.AdvanceFrame() && client.AdvanceFrame() && !client.AdvanceFrame());
    assert(client.extra_frames == 1 && !client.burst_frames);
    assert(client.inputs[0].manager.input == 2 && client.inputs[1].manager.input == 102);
    assert(client.AdvanceFrame() && !client.AdvanceFrame() && client.wait_frames == 1);
    assert(!client.AdvanceFrame() && client.AdvanceFrame());
    assert(client.inputs[0].pending.empty() && client.inputs[1].pending.empty());
    client.inputs[1].Advance();
    assert(client.inputs[1].manager.input == 104);
    assert(!client.AdvanceFrame() && client.missed_frames == 2);
    // The diagnostic period is shared, even across a per-session reset.
    client.Reset();
    assert(!client.AdvanceFrame() && client.missed_frames == 1);
    assert(!client.AdvanceFrame() && !client.AdvanceFrame());
    for (int i = 0; i < 56; ++i) {
        client.inputs[0].Append(5);
        assert(client.AdvanceFrame());
        assert(!client.AdvanceFrame());
    }
    assert(client.frame_corrections == 1 && !client.missed_frames && !client.extra_frames);
    assert(!client.state_lock.section.RecursionCount && !client.replay_lock.section.RecursionCount);
    client.selected_input = 0;
}

static void TestSpectator(CNetworkClient& client) {
    ReplayRound round;
    Replay replay;
    replay.current = &round;
    client.spectator = 1;
    MatchSetup match;
    client.replay_id = 23;
    client.received_deck = true;
    assert(client.ReadSetup(&match) && client.replay_id == 23 && client.PeerScene() == 5);
    client.replay = &replay;
    client.replay_length = 0;
    client.catchup_frames = 0;
    round.inputs.resize(2);
    assert(!client.AdvanceFrame() && client.wait_frames == 4);
    round.inputs.resize(65);
    for (int i = 0; i < 4; ++i)
        assert(!client.AdvanceFrame());
    assert(client.AdvanceFrame() && client.AdvanceFrame() && client.catchup_frames == 30);
    round.inputs.resize(64);
    assert(client.AdvanceFrame() && client.catchup_frames == 29);
    round.inputs.resize(3);
    assert(!client.AdvanceFrame() && !client.catchup_frames && client.wait_frames == 1);
    assert(!client.AdvanceFrame());
    client.recorded_inputs.resize(20);
    client.replay_length = 48;
    client.SetScene(6);
    assert(client.AdvanceFrame() && client.PeerScene() == 6);
    client.replay_length = 47;
    assert(!client.AdvanceFrame() && client.PeerScene() == 3);
    client.replay = 0;
}

static void TestHost() {
    SetStandalone(true);
    CNetworkBase* role = CreateHost();
    assert(role && role == CurrentNetwork() && role->session.listener == installed);
    CNetworkServer* host = static_cast<CNetworkServer*>(role);
    assert(installed == static_cast<INetworkUDPEventProc*>(host) && listener_changes == 1);
    TestReset(*role);
    assert(role->FrameValue() == 2 && !host->delay_samples && !host->delay_total && !host->acknowledged_frame);
    role->server_scene.scene = 4;
    role->SetScene(255);
    assert(role->PeerScene() == -1 && role->client_scene.scene == -1 && role->server_scene.scene == 4);
    TestSubmission(*role, 0);
    TestReadSetup(*role, true);
    TestHostFrames(*host);
    CheckHostCallbacks(*host);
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
    assert(role->session.peer_limit == 4 && role->standalone == 1);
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
    assert(last_size == 9 && role->session.message[7] == 0x34 && role->session.message[8] == 0x12);
    role->setup_ready = true;
    assert(role->SetupReady() && queued == 1);
    assert(!role->state_lock.section.RecursionCount);
    for (int frame = 1; frame <= 12; ++frame) {
        role->replay_offset = frame * 5;
        role->replay_id = static_cast<unsigned char>(frame + 4);
        role->PollWatch();
        assert(requested == frame / 4);
    }
    TestSubmission(*role, 1);
    TestReadSetup(*role, false);
    TestClientFrames(*client);
    TestSpectator(*client);
    CheckClientCallbacks(*client);
    INetworkUDPEventProc* during_play = installed;
    delete role;
    assert(installed == during_play && listener_changes == 4);
    g_Network = 0;
}

int main() {
    TestPackets();
    CheckSetupAndReplayPackets();
    TestHost();
    TestClient();
    return 0;
}
