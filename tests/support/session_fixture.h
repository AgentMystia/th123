#pragma once

#include "game/network_display.h"

#include <assert.h>

struct SessionFixture : public CNetworkBase {
    SessionFixture() : frame_value(0), frame_queries(0) {}

    virtual void Reset() { assert(false); }
    virtual void SubmitSetup(MatchSetup*) { assert(false); }
    virtual bool ReadSetup(MatchSetup*) { assert(false); return false; }
    virtual void SendSetup() { assert(false); }
    virtual void FinishSelection() { assert(false); }
    virtual void ReceiveSetup(const CDPP_ACK_INFO*) { assert(false); }
    virtual void PollInputs() { assert(false); }
    virtual void ReceiveInputs(CDPP_INPUT*) { assert(false); }
    virtual bool AdvanceFrame() { assert(false); return false; }
    virtual bool EnterScene(int) { assert(false); return false; }
    virtual void SetScene(int) { assert(false); }
    virtual int PeerScene() { assert(false); return 0; }
    virtual void SetDelay(int) { assert(false); }

    virtual signed char FrameValue() {
        ++frame_queries;
        return frame_value;
    }

    virtual bool Disconnected() { assert(false); return true; }
    virtual bool SetupReady() { assert(false); return false; }

    signed char frame_value;
    int frame_queries;
};
