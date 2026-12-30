#include "game/network_packets.h"

unsigned int CDPP_SCENE::Write(unsigned char* out) {
    out[0] = 1;
    out[1] = scene;
    return 2;
}

void CDPP_SCENE::Read(const unsigned char* data) {
    scene = data[1];
}

unsigned int CDPP_REQ_REPLAY::Write(unsigned char* out) {
    out[0] = 11;
    memcpy(out + 1, &offset, sizeof offset);
    out[5] = complete;
    return 6;
}

void CDPP_REQ_REPLAY::Read(const unsigned char* data) {
    memcpy(&offset, data + 1, sizeof offset);
    complete = data[5];
}

unsigned int CDPP_INPUT::Write(unsigned char* out) {
    out[0] = 3;
    unsigned char* cursor = out + 1;
    memcpy(cursor, &frame, sizeof frame);
    cursor += sizeof frame;
    *cursor++ = scene;
    *cursor++ = static_cast<unsigned char>(inputs.size());
    if (inputs.size() < 100) {
        for (unsigned int i = 0; i < inputs.size(); ++i) {
            memcpy(cursor, &inputs[i], sizeof(unsigned short));
            cursor += sizeof(unsigned short);
        }
    }
    return cursor - out;
}

void CDPP_INPUT::Read(const unsigned char* data) {
    const unsigned char* cursor = data + 1;
    memcpy(&frame, cursor, sizeof frame);
    cursor += sizeof frame;
    scene = *cursor++;
    unsigned char count = *cursor++;
    inputs.clear();
    if (count < 100) {
        for (unsigned char i = 0; i < count; ++i) {
            inputs.push_back(*reinterpret_cast<const unsigned short*>(cursor));
            cursor += sizeof(unsigned short);
        }
    }
}
