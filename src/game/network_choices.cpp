#include "game/network_roles.h"
#include "input/profile.h"

unsigned int CDPP_ACK_INFO::Write(unsigned char* out) {
    unsigned char* cursor = out;
    *cursor++ = 4;
    for (int i = 0; i < 2; ++i) {
        const std::deque<short>& deck = decks[i];
        *cursor++ = character[i];
        *cursor++ = palette[i];
        *cursor++ = deck_slot[i];
        *cursor++ = static_cast<unsigned char>(deck.size());
        for (unsigned int j = 0; j < deck.size(); ++j) {
            memcpy(cursor, &deck.at(j), sizeof(short));
            cursor += sizeof(short);
        }
        *cursor++ = control_option[i];
    }
    *cursor++ = stage;
    *cursor++ = music;
    memcpy(cursor, &seed, sizeof seed);
    cursor += sizeof seed;
    *cursor++ = replay_id;
    return cursor - out;
}

void CDPP_ACK_INFO::Read(const unsigned char* data) {
    const unsigned char* cursor = data + 1;
    for (int i = 0; i < 2; ++i) {
        character[i] = *cursor++;
        palette[i] = *cursor++;
        deck_slot[i] = *cursor++;
        const unsigned char count = *cursor++;
        decks[i].clear();
        // The original compares the byte with 255 even though the encoded
        // count cannot exceed this limit. It assumes a complete payload.
        if (count > 255) {
            stage = 0;
            music = 0;
            return;
        }
        for (unsigned char j = 0; j < count; ++j) {
            short card;
            memcpy(&card, cursor, sizeof card);
            decks[i].push_back(card);
            cursor += sizeof(short);
        }
        control_option[i] = *cursor++;
    }
    stage = *cursor++;
    music = *cursor++;
    memcpy(&seed, cursor, sizeof seed);
    cursor += sizeof seed;
    replay_id = *cursor;
}

void CNetworkServer::SendSetup() {
    setup_lock.Enter();
    bool ready = submitted;
    setup_lock.Leave();
    if (!ready)
        return;
    CDPP_ACK_INFO packet;
    setup_lock.Enter();
    packet.character[0] = static_cast<unsigned char>(setup.players[0].character);
    packet.palette[0] = setup.players[0].palette;
    packet.deck_slot[0] = setup.players[0].deck_slot;
    packet.character[1] = static_cast<unsigned char>(setup.players[1].character);
    packet.palette[1] = setup.players[1].palette;
    packet.deck_slot[1] = setup.players[1].deck_slot;
    packet.decks[0] = setup.players[0].deck;
    packet.control_option[0] = setup.players[0].controller->control_option;
    packet.stage = setup.stage;
    packet.music = setup.music;
    packet.seed = setup.seed;
    QueuePeer(packet, 0, false);
    setup_lock.Leave();
}

void CNetworkClient::SendSetup() {
    setup_lock.Enter();
    bool ready = submitted & received_deck;
    setup_lock.Leave();
    if (!ready)
        return;
    CDPP_ACK_INFO packet;
    setup_lock.Enter();
    packet.decks[1] = setup.players[1].deck;
    packet.control_option[1] = setup.players[1].controller->control_option;
    Queue(packet, 0, false);
    setup_lock.Leave();
}

void CNetworkServer::ReceiveSetup(const CDPP_ACK_INFO* packet) {
    setup_lock.Enter();
    setup.players[1].deck = packet->decks[1];
    setup.players[1].controller->control_option = packet->control_option[1];
    received_deck = true;
    setup_lock.Leave();
}

void CNetworkClient::ReceiveSetup(const CDPP_ACK_INFO* packet) {
    SectionGuard guard(setup_lock);
    if (spectator == 1) {
        if (replay_id != packet->replay_id) {
            SetScene(3);
            replay_id = packet->replay_id;
            replay_offset = 0;
            replay_length = 0;
            for (int i = 0; i < 2; ++i) {
                setup.players[i].character = packet->character[i];
                setup.players[i].palette = packet->palette[i];
                setup.players[i].deck_slot = packet->deck_slot[i];
                setup.players[i].deck = packet->decks[i];
                setup.players[i].controller->control_option = packet->control_option[i];
            }
            setup.stage = packet->stage;
            setup.music = packet->music;
            setup.seed = packet->seed;
        }
    } else {
        for (int i = 0; i < 2; ++i) {
            setup.players[i].character = packet->character[i];
            setup.players[i].palette = packet->palette[i];
            setup.players[i].deck_slot = packet->deck_slot[i];
        }
        setup.players[0].deck = packet->decks[0];
        setup.players[0].controller->control_option = packet->control_option[0];
        PlayerInfo& local = setup.players[1];
        Profile(0)->GetDeck(&local.deck, local.character, local.deck_slot);
        setup.stage = packet->stage;
        setup.music = packet->music;
        setup.seed = packet->seed;
    }
    received_deck = true;
}
