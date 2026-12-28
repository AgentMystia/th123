#include "input/device_assignment.h"

bool KeyPressed(unsigned char key, bool shift, bool alt, bool control) {
    return g_Keyboard.Pressed(key, shift, alt, control);
}

void SetKeyHeld(unsigned char key, unsigned char frames) {
    g_Keyboard.SetHeld(key, frames);
}

void ReleaseDevice(int player) {
    ClearDevice(player);
}

CInputManager* PlayerInput(int player) {
    return g_PlayerInputs[player];
}

CInputManagerCluster* MenuInput() {
    return &g_MenuInput;
}

const InputCounters* MenuCounters() {
    return &g_MenuInput.held;
}

signed char PlayerDevice(int player) {
    return g_PlayerDevices[player];
}

signed char ActiveDevice() {
    return g_MenuInput.ActiveDevice();
}

void AssignDevice(int player, bool exclusive) {
    ClaimDevice(player, exclusive);
}
