#pragma once

#include "core/handle_manager.h"
#include <deque>

// The serial is assigned by the send queue. It is separate from the payload.
class IPacket {
public:
    // Keep the explicit reset after construction of the handle. VC8 shares
    // its zero register with the generated two-deck constructor.
    IPacket() { serial = 0; }
    virtual unsigned int Write(unsigned char* out) = 0;
    virtual void Read(const unsigned char* data) = 0;

    ResourceHandle serial;
};

class CDPP_SCENE : public IPacket {
public:
    virtual unsigned int Write(unsigned char* out);
    virtual void Read(const unsigned char* data);

    signed char scene;
};

class CDPP_REQ_INFO : public IPacket {
public:
    virtual unsigned int Write(unsigned char* out);
    virtual void Read(const unsigned char*) {}
};

class CDPP_DELAY : public IPacket {
public:
    virtual unsigned int Write(unsigned char* out);
    virtual void Read(const unsigned char* data) { frames = data[1]; }

    signed char frames;
};

class CDPP_TERMINATE : public IPacket {
public:
    virtual unsigned int Write(unsigned char* out);
    virtual void Read(const unsigned char*) {}
};

class CDPP_REQ_REPLAY : public IPacket {
public:
    virtual unsigned int Write(unsigned char* out);
    virtual void Read(const unsigned char* data) {
        memcpy(&offset, data + 1, sizeof offset);
        replay_id = data[5];
    }

    int offset;
    unsigned char replay_id;
};

class CDPP_INPUT : public IPacket {
public:
    virtual unsigned int Write(unsigned char* out);
    virtual void Read(const unsigned char* data);

    unsigned int frame;
    signed char scene;
    std::deque<unsigned short> inputs;
};

TH123_SIZE(CDPP_SCENE, 0x0c);
TH123_SIZE(CDPP_REQ_INFO, 0x08);
TH123_SIZE(CDPP_DELAY, 0x0c);
TH123_SIZE(CDPP_TERMINATE, 0x08);
TH123_SIZE(CDPP_REQ_REPLAY, 0x10);
TH123_SIZE(CDPP_INPUT, 0x24);
TH123_OFFSET(CDPP_INPUT, inputs, 0x10);

// Both roles use the same wire format. During player selection each side
// supplies its own deck. A spectator receives both decks and the replay ID.
class CDPP_ACK_INFO : public IPacket {
public:
    virtual unsigned int Write(unsigned char* out);
    virtual void Read(const unsigned char* data);

    unsigned char character[2];
    char palette[2];
    signed char deck_slot[2];
    std::deque<short> decks[2];
    unsigned char control_option[2];
    signed char stage;
    signed char music;
    unsigned int seed;
    unsigned char replay_id;
};

TH123_SIZE(CDPP_ACK_INFO, 0x44);
TH123_OFFSET(CDPP_ACK_INFO, decks, 0x10);
TH123_OFFSET(CDPP_ACK_INFO, control_option, 0x38);
TH123_OFFSET(CDPP_ACK_INFO, seed, 0x3c);
TH123_OFFSET(CDPP_ACK_INFO, replay_id, 0x40);

class CDPP_REPLAY : public IPacket {
public:
    virtual unsigned int Write(unsigned char* out);
    virtual void Read(const unsigned char* data);

    int offset;
    unsigned int length;
    unsigned char replay_id;
    std::deque<unsigned short> inputs;
};

TH123_SIZE(CDPP_REPLAY, 0x28);
TH123_OFFSET(CDPP_REPLAY, inputs, 0x14);

class CDPP_SCENE_ACK : public IPacket {
public:
    virtual unsigned int Write(unsigned char* out);
    virtual void Read(const unsigned char* data);

    signed char scene;
};

TH123_SIZE(CDPP_SCENE_ACK, 0x0c);
