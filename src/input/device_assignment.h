#pragma once

#include "input/controls.h"

// Inlined into both the input entry points and match initialization.
static __forceinline void ClearDevice(int player) {
    g_PlayerInputs[player] = NULL;
    g_PlayerDevices[player] = kNoDevice;
}

static __forceinline void ClaimDevice(int player, bool exclusive) {
    if (g_PlayerInputs[player]) {
        return;
    }
    g_PlayerDevices[player] = g_MenuInput.ActiveDevice();

    if (g_PlayerDevices[0] == g_PlayerDevices[1]) {
        if (exclusive) {
            g_PlayerDevices[player] = kNoDevice;
            return;
        }

        switch (player) {
        case 0:
            ClearDevice(1);
            break;
        case 1:
            ClearDevice(0);
            break;
        }
    }

    if (g_PlayerDevices[player] >= 0) {
        g_PlayerInputs[player] = &g_Gamepads[g_PlayerDevices[player]];
    } else {
        g_PlayerInputs[player] = &g_KeyboardInput;
    }
}
