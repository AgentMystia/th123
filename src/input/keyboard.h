#pragma once

#include <vector>
#include "layout.h"

// Tracks individual key presses and modifier chords independently of player bindings.
class Keyboard {
public:
    Keyboard();
    void Reset();
    void Update();
    void Watch(unsigned char key);
    bool Pressed(unsigned char key, bool need_shift, bool need_alt, bool need_control) const;
    void SetHeld(unsigned char key, unsigned char frames);

    unsigned held[256];
    std::vector<unsigned char> watched;
    bool shift;
    bool alt;
    bool control;
};

TH123_SIZE(Keyboard, 0x414);
TH123_OFFSET(Keyboard, watched, 0x400);
TH123_OFFSET(Keyboard, shift, 0x410);
TH123_OFFSET(Keyboard, alt, 0x411);
TH123_OFFSET(Keyboard, control, 0x412);
