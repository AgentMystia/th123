#include "input/keyboard.h"
#include "input/direct_input.h"
#include <string.h>

// VC8 keeps the vector insertion and clear operations out of line. The clear
// helper receives its vector on the stack even in the optimized keyboard code.
typedef std::vector<unsigned char> KeyList;
template __declspec(noinline) KeyList::iterator KeyList::insert(
    KeyList::iterator, KeyList::const_reference);

__declspec(noinline) void __stdcall ClearWatched(KeyList& keys) {
    __declspec(align(8)) KeyList::iterator last = keys.end();
    keys.erase(keys.begin(), last);
}

bool DirectInput::KeyDown(unsigned char key) const {
    return keyboard_state.KeyDown(key);
}

Keyboard::Keyboard() {}

void Keyboard::Reset() {
    memset(held, 0, sizeof(held));
    ClearWatched(watched);
    shift = false;
    alt = false;
    control = false;
}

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

void Keyboard::Watch(unsigned char key) {
    for (size_t i = 0; i < watched.size(); ++i) {
        if (watched.at(i) == key) {
            return;
        }
    }
    watched.push_back(key);
}
