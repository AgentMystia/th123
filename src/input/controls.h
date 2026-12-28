#pragma once

#include "input/input_manager.h"
#include "input/keyboard.h"
#include <vector>

extern Keyboard g_Keyboard;
extern CInputManagerEx g_KeyboardInput;
extern std::vector<CInputManagerEx> g_Gamepads;
extern CInputManagerCluster g_MenuInput;
extern signed char g_PlayerDevices[2];
extern CInputManager* g_PlayerInputs[2];

// Sample the configured devices, advance the screen fade, then update the menu stack.
void UpdateInput();

// Modifier flags require the named modifier. Additional modifiers are allowed.
bool KeyPressed(unsigned char key, bool shift = false, bool alt = false, bool control = false);
void SetKeyHeld(unsigned char key, unsigned char frames);

CInputManagerCluster* MenuInput();
const InputCounters* MenuCounters();
signed char ActiveDevice();

// Player indices are 0 and 1. A free slot claims the active device, rejecting
// conflicts in exclusive mode or transferring the device otherwise.
void AssignDevice(int player, bool exclusive);
void ReleaseDevice(int player);
CInputManager* PlayerInput(int player);
signed char PlayerDevice(int player);
