#pragma once

#include "game/network_display.h"

#include <assert.h>

CNetworkBase::~CNetworkBase() {}

struct SessionFixture : public CNetworkBase {
    SessionFixture() : frame_value(0), frame_queries(0) {}

    virtual void Unknown04() { assert(false); }
    virtual void Unknown08() { assert(false); }
    virtual void Unknown0c() { assert(false); }
    virtual void Unknown10() { assert(false); }
    virtual void Unknown14() { assert(false); }
    virtual void Unknown18() { assert(false); }
    virtual void Unknown1c() { assert(false); }
    virtual void Unknown20() { assert(false); }
    virtual void Unknown24() { assert(false); }
    virtual void Unknown28() { assert(false); }
    virtual void Unknown2c() { assert(false); }
    virtual void Unknown30() { assert(false); }
    virtual void Unknown34() { assert(false); }

    virtual signed char FrameValue() {
        ++frame_queries;
        return frame_value;
    }

    signed char frame_value;
    int frame_queries;
};
