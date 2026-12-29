#pragma once

#include "replay/replay.h"

// Scenario playback and the public replay methods use the same queue operations.
// Peek takes the lock itself. Pop expects the caller to own the round.
namespace ReplayInput {

static __forceinline unsigned short Peek(Replay* replay, unsigned short* out) {
    SectionGuard guard(replay->lock);
    unsigned short& value = *out;
    if (!replay->current->inputs.empty())
        value = replay->current->inputs.front();
    else
        value = 0;
    return value;
}

static __forceinline unsigned short Pop(ReplayRound& round, unsigned short* out) {
    if (!round.inputs.empty()) {
        *out = round.inputs.front();
        round.inputs.pop_front();
    } else {
        *out = 0;
    }
    return *out;
}

} // namespace ReplayInput
