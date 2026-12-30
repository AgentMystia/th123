#pragma once

#include "layout.h"
#include <deque>

// The serial is assigned by the send queue. It is separate from the payload.
class IPacket {
public:
    IPacket() : serial(0) {}
    virtual unsigned int Write(unsigned char* out) = 0;
    virtual void Read(const unsigned char* data) = 0;

    unsigned int serial;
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
    virtual void Read(const unsigned char* data);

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
    virtual void Read(const unsigned char* data);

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
