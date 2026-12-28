#include "replay/replay.h"
#include "game/mode.h"
#include "input/controls.h"
#include "input/direct_input.h"

void Replay::PushInput(unsigned short input) {
    SectionGuard guard(lock);
    current->Append(input);
}

unsigned short Replay::PeekInput(unsigned short* value) {
    lock.Enter();
    if (!current->inputs.empty())
        *value = current->inputs.front();
    else
        *value = 0;
    unsigned short next = *value;
    lock.Leave();
    return next;
}

void Replay::CopyInputs(ReplayRound::Inputs& dest) {
    SectionGuard guard(lock);
    // The destination keeps its prefix between calls.
    for (size_t i = dest.size(); i < current->inputs.size(); ++i) {
        dest.push_back(current->inputs[i]);
    }
}

void Replay::RecordFrame() {
    // Only the first input word carries the six local function keys.
    unsigned short keys = 0;
    if (!CurrentNetwork()) {
        if (KeyPressed(DIK_F1)) {
            keys |= 0x8000;
        }
        if (KeyPressed(DIK_F2)) {
            keys |= 0x4000;
        }
        if (KeyPressed(DIK_F3)) {
            keys |= 0x2000;
        }
        if (KeyPressed(DIK_F5)) {
            keys |= 0x1000;
        }
        if (KeyPressed(DIK_F6)) {
            keys |= 0x0800;
        }
        if (KeyPressed(DIK_F7)) {
            keys |= 0x0400;
        }
    }
    if (sources[0]) {
        PushInput((sources[0]->output & 0x03ff) | keys);
    }
    if (sources[1]) {
        PushInput(sources[1]->output & 0x03ff);
    }
}

inline unsigned short Replay::ReadInput() {
    unsigned short value;
    lock.Enter();
    current->PopInput(&value);
    lock.Leave();
    return value;
}

void Replay::PlayFrame() {
    if (header.players & 1) {
        const unsigned short keys = ReadInput();
        playback[0].input = keys & 0x03ff;
        SetKeyHeld(DIK_F1, (keys & 0x8000) > 0);
        SetKeyHeld(DIK_F2, (keys & 0x4000) > 0);
        SetKeyHeld(DIK_F3, (keys & 0x2000) > 0);
        SetKeyHeld(DIK_F5, (keys & 0x1000) > 0);
        SetKeyHeld(DIK_F6, (keys & 0x0800) > 0);
        SetKeyHeld(DIK_F7, (keys & 0x0400) > 0);
    }
    if (header.players & 2) {
        playback[1].input = ReadInput() & 0x03ff;
    }
}
