#include "input/input_manager.h"

void CInputManagerEx::Update() {
    if (playback) {
        if (input & kInputLeft) {
            if (held.horizontal > 0) {
                held.horizontal = 0;
            }
            --held.horizontal;
        } else if (input & kInputRight) {
            if (held.horizontal < 0) {
                held.horizontal = 0;
            }
            ++held.horizontal;
        } else {
            held.horizontal = 0;
        }

        if (input & kInputUp) {
            if (held.vertical > 0) {
                held.vertical = 0;
            }
            --held.vertical;
        } else if (input & kInputDown) {
            if (held.vertical < 0) {
                held.vertical = 0;
            }
            ++held.vertical;
        } else {
            held.vertical = 0;
        }

        for (int i = 0; i < kInputButtonCount; ++i) {
            if (input & (kInputFirstButton << i)) {
                ++held.buttons[i];
            } else {
                held.buttons[i] = 0;
            }
        }
        output = input;
    } else {
        CInputManager::Update();
        output = 0;
        if (held.horizontal < 0) {
            output |= kInputLeft;
        } else if (held.horizontal > 0) {
            output |= kInputRight;
        }

        if (held.vertical < 0) {
            output |= kInputUp;
        } else if (held.vertical > 0) {
            output |= kInputDown;
        }

        for (int i = 0; i < kInputButtonCount; ++i) {
            if (held.buttons[i]) {
                output |= kInputFirstButton << i;
            }
        }
    }
}
