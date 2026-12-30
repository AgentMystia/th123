#pragma once

static void FillChoices(CDPP_ACK_INFO& setup) {
    for (int i = 0; i < 2; ++i) {
        setup.character[i] = 4 + i;
        setup.palette[i] = 1 + i;
        setup.deck_slot[i] = 2 + i;
        setup.control_option[i] = 6 + i;
    }
    setup.decks[0].push_back(0x1234);
    setup.decks[0].push_back(99);
    setup.decks[1].push_back(10);
    setup.stage = 11;
    setup.music = 12;
    setup.seed = 0x11223344;
    setup.replay_id = 15;
}

static void CheckSetupAndReplayPackets() {
    unsigned char bytes[256];
    CDPP_ACK_INFO choices;
    FillChoices(choices);
    const unsigned char expected[] = {
        4, 4, 1, 2, 2, 0x34, 0x12, 99, 0, 6,
        5, 2, 3, 1, 10, 0, 7, 11, 12, 0x44, 0x33, 0x22, 0x11, 15
    };
    assert(!choices.serial && choices.Write(bytes) == sizeof expected);
    assert(!memcmp(bytes, expected, sizeof expected));
    CDPP_ACK_INFO restored;
    restored.decks[0].resize(20);
    restored.Read(expected);
    assert(restored.decks[0] == choices.decks[0] && restored.decks[1] == choices.decks[1]);
    assert(restored.stage == 11 && restored.music == 12 && restored.seed == 0x11223344);
    assert(restored.replay_id == 15 && restored.control_option[1] == 7);

    CDPP_REPLAY source;
    source.offset = 100;
    source.length = 152;
    source.replay_id = 13;
    CDPP_REPLAY playback;
    for (unsigned int i = 0; i <= 101; ++i) {
        if (i == 0 || i == 1 || i == 60 || i == 100 || i == 101) {
            unsigned size = source.Write(bytes);
            assert(bytes[0] == 9 && bytes[1] && size == 2u + bytes[1] && size <= sizeof bytes);
            playback.Read(bytes);
            assert(playback.replay_id == 13);
            if (i <= 100) {
                assert(playback.inputs == source.inputs);
                assert(playback.offset == 100 && playback.length == 152);
            } else {
                assert(playback.inputs.empty() && !playback.offset && !playback.length);
            }
        }
        source.inputs.push_back(static_cast<unsigned short>(i * 131));
    }
}

// Exercise both secondary vtables with the same two-byte scene messages.
static void CheckScenes(CNetworkBase& role, bool host) {
    role.client_scene.scene = role.server_scene.scene = 4;
    unsigned char change[] = {1, 5};
    unsigned char ack[] = {2, 4};
    replies = 0;
    if (host) {
        installed->PeerMessage(0, change, 2);
        assert(!replies && role.client_scene.scene == 5);
        installed->PeerMessage(0, ack, 2);
        assert(!replies && role.client_scene.scene == 4);
        change[1] = 4;
        installed->PeerMessage(0, change, 2);
    } else {
        installed->Receive(change, 2);
        assert(!replies && role.server_scene.scene == 5);
        installed->Receive(ack, 2);
        assert(!replies && role.server_scene.scene == 4);
        change[1] = 4;
        installed->Receive(change, 2);
    }
    assert(replies == 1 && reply_tracked && reply_interval == 80);
    assert(last_size == 2 && !memcmp(role.session.message, ack, 2));
    assert(!role.state_lock.section.RecursionCount);
}

static void CheckHostCallbacks(CNetworkServer& host) {
    dispatching = true;
    CheckScenes(host, true);
    SessionRequest join = {};
    const SessionIdentity* identity = 0;
    unsigned short size = 0;
    int flags = 0;
    host.allow_spectators = true;
    host.host_ready = false;
    assert(installed->Admission(1, &flags, &join, sizeof join, &identity, &size) == 9 && flags == 1);
    join.playing = true;
    assert(installed->Admission(0, &flags, &join, sizeof join, &identity, &size) == 9 && flags == -1);
    join.name_length = 4;
    memcpy(join.name, "peer", 5);
    assert(!installed->Admission(0, &flags, &join, sizeof join, &identity, &size));
    assert(identity == &host.identity && size == sizeof host.identity && flags == 16);
    assert(host.host_ready && !strcmp(host.identity.names[1], "peer"));
    assert(installed->Admission(0, &flags, &join, sizeof join, &identity, &size) == 9 && flags == -1);
    assert(installed->Admission(1, &flags, &join, sizeof join, &identity, &size) == 9 && flags == -1);
    join.playing = false;
    assert(!installed->Admission(1, &flags, &join, sizeof join, &identity, &size) && flags == 17);
    host.allow_spectators = false;
    assert(installed->Admission(1, &flags, &join, sizeof join, &identity, &size) == 9 && !flags);

    unsigned char bytes[256];
    CDPP_INPUT frame;
    frame.scene = 4;
    frame.frame = 6;
    frame.inputs.push_back(0x123);
    host.input_packet.frame = 5;
    host.acknowledged_frame = 1;
    installed->PeerMessage(0, bytes, frame.Write(bytes));
    assert(host.acknowledged_frame == 1);
    host.input_packet.frame = 6;
    installed->PeerMessage(0, bytes, frame.Write(bytes));
    assert(host.buttons[1] == 0x123 && host.acknowledged_frame == 6);
    frame.inputs.clear();
    frame.frame = 3;
    installed->PeerMessage(0, bytes, frame.Write(bytes));
    assert(!host.buttons[1] && host.acknowledged_frame == 6);
    unsigned char delay[] = {7, 253};
    installed->PeerMessage(0, delay, sizeof delay);
    assert(host.delay[1] == -3);

    CDPP_ACK_INFO setup;
    FillChoices(setup);
    host.received_deck = false;
    installed->PeerMessage(0, bytes, setup.Write(bytes));
    assert(host.received_deck && host.setup.players[1].deck == setup.decks[1]);
    assert(host.players[1].control_option == 7);
    unsigned char request[] = {5};
    host.submitted = false;
    replies = 0;
    installed->PeerMessage(0, request, 1);
    assert(!replies);
    host.submitted = true;
    installed->PeerMessage(0, request, 1);
    assert(replies == 1 && !reply_peer && !reply_interval && !reply_tracked);
    CDPP_ACK_INFO sent;
    sent.Read(host.session.message);
    assert(sent.decks[0] == host.setup.players[0].deck && sent.decks[1].empty());

    host.recorded_inputs.clear();
    for (int i = 0; i < 64; ++i)
        host.recorded_inputs.push_back(static_cast<unsigned short>(i + 100));
    host.replay_id = 5;
    host.replay_length = 120;
    CDPP_REQ_REPLAY watch;
    watch.offset = 1;
    watch.replay_id = 4;
    installed->PeerMessage(2, bytes, watch.Write(bytes));
    assert(replies == 2 && reply_peer == 2 && !reply_interval && !reply_tracked);
    sent.Read(host.session.message);
    assert(sent.decks[1] == host.setup.players[1].deck && sent.replay_id == 5);
    watch.replay_id = 5;
    installed->PeerMessage(2, bytes, watch.Write(bytes));
    assert(replies == 3 && reply_peer == 2 && reply_interval == 160 && !reply_tracked);
    CDPP_REPLAY stream;
    stream.Read(host.session.message);
    assert(stream.offset == 61 && stream.length == 120 && stream.replay_id == 5);
    assert(stream.inputs.size() == 60 && stream.inputs[0] == 160 && stream.inputs[59] == 101);
    watch.offset = 62;
    installed->PeerMessage(2, bytes, watch.Write(bytes));
    stream.Read(host.session.message);
    assert(stream.offset == 64 && stream.inputs.size() == 2 && stream.inputs[0] == 163);

    host.setup_ready = false;
    unsigned char end[] = {8};
    installed->PeerMessage(1, end, 1);
    assert(!host.setup_ready);
    installed->PeerMessage(0, end, 1);
    assert(host.setup_ready && replies == 4);
    assert(!host.state_lock.section.RecursionCount && !host.setup_lock.section.RecursionCount);
    dispatching = false;
}

static void CheckClientCallbacks(CNetworkClient& client) {
    dispatching = true;
    CheckScenes(client, false);
    unsigned char bytes[256];
    CDPP_INPUT inputs;
    inputs.frame = 4;
    inputs.scene = 3;
    for (int i = 4; i; --i)
        inputs.inputs.push_back(static_cast<unsigned short>(i));
    client.inputs[0].pending.clear();
    client.inputs[1].pending.clear();
    client.input_packet.frame = 2;
    installed->Receive(bytes, inputs.Write(bytes));
    assert(client.input_packet.frame == 2);
    inputs.scene = 4;
    installed->Receive(bytes, inputs.Write(bytes));
    assert(client.input_packet.frame == 4);
    assert(client.inputs[1].pending.size() == 2 && client.inputs[1].pending[0] == 1);
    assert(client.inputs[0].pending.size() == 2 && client.inputs[0].pending[1] == 4);
    installed->Receive(bytes, inputs.Write(bytes));
    assert(client.inputs[0].pending.size() == 2);

    CDPP_ACK_INFO choices;
    FillChoices(choices);
    client.spectator = 0;
    CardDeck& local = Profile(0)->decks[5][3];
    local.clear();
    local.push_back(154);
    client.received_deck = false;
    installed->Receive(bytes, choices.Write(bytes));
    assert(client.received_deck && client.setup.stage == 11 && client.setup.seed == 0x11223344);
    assert(client.setup.players[0].deck == choices.decks[0] && client.setup.players[1].deck == local);
    assert(client.players[0].control_option == 6);
    client.players[1].control_option = 4;
    unsigned char request[] = {5};
    client.submitted = true;
    replies = 0;
    installed->Receive(request, 1);
    assert(replies == 1 && !reply_interval && !reply_tracked);
    CDPP_ACK_INFO sent;
    sent.Read(client.session.message);
    assert(sent.decks[1] == local && sent.control_option[1] == 4);

    client.spectator = 1;
    client.replay_id = 14;
    client.replay_length = client.replay_offset = 5;
    installed->Receive(bytes, choices.Write(bytes));
    assert(client.PeerScene() == 3 && client.replay_id == 15);
    assert(!client.replay_offset && !client.replay_length);
    assert(client.setup.players[1].deck == choices.decks[1] && client.players[1].control_option == 7);

    ReplayRound round;
    Replay replay;
    replay.current = &round;
    client.replay = &replay;
    client.recorded_inputs.clear();
    CDPP_REPLAY packet;
    packet.offset = 3;
    packet.length = 22;
    packet.replay_id = 15;
    packet.inputs.push_back(44);
    packet.inputs.push_back(33);
    installed->Receive(bytes, packet.Write(bytes));
    assert(client.replay_length == 22 && !client.replay_offset && round.inputs.empty());
    packet.inputs.push_back(22);
    installed->Receive(bytes, packet.Write(bytes));
    assert(client.replay_offset == 3 && client.recorded_inputs.size() == 3);
    assert(client.recorded_inputs[0] == 22 && round.inputs.size() == 3 && round.inputs[2] == 44);
    unsigned int length = packet.Write(bytes);
    bytes[0] = 10;
    installed->Receive(bytes, length);
    assert(round.inputs.size() == 3);
    client.SetScene(5);
    packet.replay_id = 14;
    installed->Receive(bytes, packet.Write(bytes));
    assert(client.PeerScene() == 3 && round.inputs.size() == 3);
    CDPP_REQ_REPLAY watch;
    watch.offset = 1;
    watch.replay_id = 15;
    installed->PeerMessage(2, bytes, watch.Write(bytes));
    assert(reply_peer == 2 && reply_interval == 160);
    packet.Read(client.session.message);
    assert(packet.inputs.size() == 2 && packet.inputs[0] == 44 && packet.inputs[1] == 33);
    client.replay = 0;
    client.setup_ready = false;
    unsigned char end[] = {8};
    installed->Receive(end, 1);
    assert(client.setup_ready && last_size == 1 && *client.session.message == 8 && !reply_tracked);
    assert(reply_interval == 80 && !client.state_lock.section.RecursionCount);
    assert(!client.setup_lock.section.RecursionCount && !client.replay_lock.section.RecursionCount);
    dispatching = false;
}
