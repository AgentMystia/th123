#include "game/network_display.h"
#include "core/compression.h"
#include "replay/replay.h"

unsigned int CDPP_REPLAY::Write(unsigned char* out) {
    unsigned char data[256];
    unsigned char* cursor = data;
    out[0] = 9;
    memcpy(cursor, &offset, sizeof offset);
    cursor += sizeof offset;
    memcpy(cursor, &length, sizeof length);
    cursor += sizeof length;
    *cursor++ = replay_id;
    *cursor++ = static_cast<unsigned char>(inputs.size());
    for (unsigned int i = 0; i < inputs.size(); ++i) {
        memcpy(cursor, &inputs[i], sizeof(unsigned short));
        cursor += sizeof(unsigned short);
    }
    out[1] = static_cast<unsigned char>(CompressBlock(data, cursor - data, out + 2, 254));
    return out[1] + 2;
}

void CDPP_REPLAY::Read(const unsigned char* data) {
    // The reader expects a complete compressed replay block.
    unsigned char decoded[256];
    DecompressBlock(const_cast<unsigned char*>(data) + 2, data[1], decoded, sizeof decoded);
    const unsigned char* cursor = decoded;
    memcpy(&offset, cursor, sizeof offset);
    cursor += sizeof offset;
    memcpy(&length, cursor, sizeof length);
    cursor += sizeof length;
    replay_id = *cursor++;
    unsigned char count = *cursor++;
    inputs.clear();
    if (count > 100) {
        offset = 0;
        length = 0;
        return;
    }
    for (unsigned char i = 0; i < count; ++i) {
        inputs.push_back(*reinterpret_cast<const unsigned short*>(cursor));
        cursor += sizeof(unsigned short);
    }
}

void CNetworkBase::ReceiveReplay(CDPP_REPLAY* packet) {
    if (packet->replay_id != replay_id) {
        SetScene(3);
        return;
    }
    unsigned int count = packet->offset - replay_offset;
    replay_length = packet->length;
    // Newest first on the wire. Consume only the missing suffix, in time order.
    if (count <= packet->inputs.size()) {
        replay_offset = packet->offset;
        while (count) {
            --count;
            replay_lock.Enter();
            unsigned short input = packet->inputs[count];
            recorded_inputs.push_back(input);
            replay_lock.Leave();
            replay->PushInput(input);
        }
    }
}

void CNetworkBase::SendReplay(unsigned int peer, const CDPP_REQ_REPLAY* request) {
    if (request->replay_id != replay_id) {
        CDPP_ACK_INFO choices;
        setup_lock.Enter();
        for (int i = 0; i < 2; ++i) {
            choices.character[i] = static_cast<unsigned char>(setup.players[i].character);
            choices.palette[i] = setup.players[i].palette;
            choices.deck_slot[i] = setup.players[i].deck_slot;
            choices.decks[i] = setup.players[i].deck;
            choices.control_option[i] = setup.players[i].controller->control_option;
        }
        choices.stage = setup.stage;
        choices.music = setup.music;
        choices.seed = setup.seed;
        choices.replay_id = replay_id;
        QueuePeer(choices, 0, false, peer);
        setup_lock.Leave();
    } else {
        CDPP_REPLAY packet;
        packet.offset = request->offset;
        packet.replay_id = replay_id;
        packet.length = replay_length;
        replay_lock.Enter();
        for (unsigned int i = request->offset; i < request->offset + 60; ++i) {
            if (i >= recorded_inputs.size())
                break;
            packet.inputs.push_front(recorded_inputs[i]);
            ++packet.offset;
        }
        replay_lock.Leave();
        QueuePeer(packet, 160, false, peer);
    }
}
