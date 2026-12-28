#include "input/keyboard.h"
#include "input/direct_input.h"

bool DirectInput::KeyDown(unsigned char key) const {
    return keyboard_state.KeyDown(key);
}

Keyboard::Keyboard() {}

void Keyboard::Update() {
    for (size_t i = 0; i < watched.size(); ++i) {
        unsigned char key = watched.at(i);
        if (g_DirectInput.keyboard_state.KeyDown(key)) {
            ++held[key];
        } else {
            held[key] = 0;
        }
    }
    shift = g_DirectInput.keyboard_state.KeyDown(DIK_LSHIFT) ||
            g_DirectInput.keyboard_state.KeyDown(DIK_RSHIFT);
    alt = g_DirectInput.keyboard_state.KeyDown(DIK_LMENU) ||
          g_DirectInput.keyboard_state.KeyDown(DIK_RMENU);
    control = g_DirectInput.keyboard_state.KeyDown(DIK_LCONTROL) ||
              g_DirectInput.keyboard_state.KeyDown(DIK_RCONTROL);
}

bool Keyboard::Pressed(unsigned char key, bool need_shift, bool need_alt,
                       bool need_control) const {
    if (held[key] != 1) {
        return false;
    }
    if (need_shift && !shift) {
        return false;
    }
    if (need_alt && !alt) {
        return false;
    }
    if (need_control && !control) {
        return false;
    }
    return true;
}

void Keyboard::SetHeld(unsigned char key, unsigned char frames) {
    held[key] = frames;
}
