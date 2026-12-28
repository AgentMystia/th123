#pragma once

#ifndef DIRECTINPUT_VERSION
#define DIRECTINPUT_VERSION 0x0800
#endif

#include <windows.h>
#include <dinput.h>
#include <vector>
#include "layout.h"

struct KeyboardState {
    unsigned char keys[256];

    bool KeyDown(unsigned char key) const {
        return (keys[key] & 0x80) != 0;
    }
};

TH123_SIZE(KeyboardState, 0x100);

// Raw state from DirectInput 8. Gamepad pointers last until the pad array is resized.
class DirectInput {
public:
    DirectInput();
    ~DirectInput();
    bool KeyDown(unsigned char key) const;
    const DIJOYSTATE* Gamepad(int device) const;
    unsigned ButtonCount(int device) const;

    HWND window;
    IDirectInput8A* input;
    IDirectInputDevice8A* keyboard;
    IDirectInputDevice8A* mouse;
    std::vector<IDirectInputDevice8A*> pads;
    KeyboardState keyboard_state;
    int pad_count;
    std::vector<DIJOYSTATE> pad_states;
    std::vector<unsigned> button_counts;

private:
    __forceinline const DIJOYSTATE& PadState(int index) const {
        return pad_states[index];
    }
};

TH123_SIZE(DIJOYSTATE, 0x50);
TH123_OFFSET(DIJOYSTATE, rgbButtons, 0x30);
TH123_SIZE(DirectInput, 0x144);
TH123_OFFSET(DirectInput, keyboard, 0x08);
TH123_OFFSET(DirectInput, mouse, 0x0c);
TH123_OFFSET(DirectInput, pads, 0x10);
TH123_OFFSET(DirectInput, keyboard_state, 0x20);
TH123_OFFSET(DirectInput, pad_count, 0x120);
TH123_OFFSET(DirectInput, pad_states, 0x124);
TH123_OFFSET(DirectInput, button_counts, 0x134);

extern DirectInput g_DirectInput;
extern DIMOUSESTATE2 g_MouseState;

bool __stdcall InitializeDirectInput(HWND window, HINSTANCE instance);
void ShutdownDirectInput();
bool InitializeKeyboard();
bool InitializeGamepads();
bool InitializeMouse();
void PollGamepads();

// EnumObjects callback for the pad most recently added during enumeration.
BOOL CALLBACK SetGamepadRange(const DIDEVICEOBJECTINSTANCEA* axis, void* context);
