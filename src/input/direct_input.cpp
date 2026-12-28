#include "input/direct_input.h"

DIMOUSESTATE2 g_MouseState;

const DIJOYSTATE* DirectInput::Gamepad(int device) const {
    if (device < 0 || device >= pad_count) {
        return NULL;
    }
    return &PadState(device);
}

unsigned DirectInput::ButtonCount(int device) const {
    if (device < 0 || device >= pad_count) {
        return 0;
    }
    return button_counts[device];
}

void PollGamepads() {
    if (g_DirectInput.input) {
        for (int i = 0; i < g_DirectInput.pad_count; ++i) {
            if (g_DirectInput.pads[i]) {
                // Read the state even if reacquiring the device fails.
                if (FAILED(g_DirectInput.pads[i]->Poll())) {
                    g_DirectInput.pads[i]->Acquire();
                }
                g_DirectInput.pads[i]->GetDeviceState(sizeof(DIJOYSTATE),
                                                       &g_DirectInput.pad_states[i]);
            }
        }
    }
}
