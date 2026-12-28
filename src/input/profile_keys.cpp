#include "input/profile_keys.h"
#include "input/profile.h"
#include "input/controls.h"
#include "input/direct_input.h"
#include "core/sound.h"
#include <stdlib.h>

bool CProfileKeyConfig::Capture() {
    if (slot >= kSlotCount) {
        return false;
    }

    // The latch is updated once per frame, so a chord can fill several slots.
    bool pressed = false;
    for (int key = 1; key < 255; ++key) {
        if (key == DIK_KANJI || !g_DirectInput.KeyDown(static_cast<unsigned char>(key))) {
            continue;
        }

        pressed = true;
        if (held || slot >= kSlotCount) {
            continue;
        }
        if (bindings.device != kKeyboardDevice) {
            ClearBindings(0);
            slot = 0;
            bindings.device = kKeyboardDevice;
        }
        if (!AlreadyBound(0, key)) {
            bindings.keys[slot] = key;
            ++slot;
            PlaySystemSound(kMenuConfirm);
        }
    }

    for (int device = 0; device < g_DirectInput.pad_count; ++device) {
        if (abs(g_DirectInput.Gamepad(device)->lX) > kStickDeadZone ||
            abs(g_DirectInput.Gamepad(device)->lY) > kStickDeadZone) {
            pressed = true;
            if (!held && (bindings.device < 0 || slot < kFirstButtonBinding)) {
                bindings.device = static_cast<signed char>(device);
                slot = kFirstButtonBinding;
                PlaySystemSound(kMenuConfirm);
                ClearBindings(kFirstButtonBinding);
            }
            continue;
        }

        for (int button = 0; button < kPadButtons; ++button) {
            if (!g_DirectInput.Gamepad(device)->rgbButtons[button]) {
                continue;
            }
            pressed = true;
            if (held || slot >= kSlotCount) {
                continue;
            }
            if (bindings.device < 0 || slot < kFirstButtonBinding) {
                // The first button selects the pad. Its axes need no key bindings.
                ClearBindings(0);
                bindings.device = static_cast<signed char>(device);
                slot = kFirstButtonBinding;
                PlaySystemSound(kMenuConfirm);
                break;
            }
            if (!AlreadyBound(kFirstButtonBinding, button)) {
                bindings.keys[slot] = button;
                ++slot;
                PlaySystemSound(kMenuConfirm);
                if (slot - kFirstButtonBinding >=
                    static_cast<int>(g_DirectInput.ButtonCount(device))) {
                    slot = kSlotCount;
                }
            }
        }
    }

    if (pressed) {
        ++held;
    } else {
        held = 0;
        if (slot == kSlotCount) {
            return false;
        }
    }
    return true;
}

bool CProfileKeyConfig::Update() {
    guides[0].Update();
    guides[1].Update();
    if (KeyPressed(DIK_ESCAPE)) {
        PlaySystemSound(kMenuCancel);
        return false;
    }

    if (!Capture()) {
        if (abs(g_MenuController->held.horizontal) == 1) {
            PlaySystemSound(kMenuMove);
            control_option = 1 - control_option;
            UpdateChoices();
        }
        if (g_MenuController->held.buttons[0] == 1) {
            guides[0].visible = false;
            guides[1].visible = true;
            PlaySystemSound(kMenuConfirm);
            if (bindings.device == kKeyboardDevice) {
                profile->keyboard = bindings;
            } else {
                profile->gamepad = bindings;
            }
            profile->controller.control_option = control_option;
            profile->SelectDevice(bindings.device);
            profile->Save();
            if (player == 0) {
                ReleaseDevice(player);
                AssignDevice(player, false);
            } else if (player == 1) {
                ReleaseDevice(player);
                AssignDevice(player, true);
            }
            return false;
        }
    }
    return true;
}

void CProfileKeyConfig::Draw() {
    const double step_x = 16.0;
    const double step_y = 20.0;
    float row = static_cast<float>(slot);
    DrawMenuCursor(anchor->position.x + row * step_x, anchor->position.y + row * step_y, 512.0f);
    design.Draw();
    float x = anchor->position.x + 176.0;
    float y = anchor->position.y;
    if (bindings.device == kKeyboardDevice) {
        for (int i = 0; i < kSlotCount; ++i) {
            if (bindings.keys[i] >= 0) {
                key_tiles.Draw(x, y, bindings.keys[i] % 8, bindings.keys[i] / 8);
            }
            x += step_x;
            y += step_y;
        }
    } else if (bindings.device >= 0) {
        for (int i = 0; i < kFirstButtonBinding; ++i) {
            pad_tiles.Draw(x, y, i, 0);
            x += step_x;
            y += step_y;
        }
        for (int i = kFirstButtonBinding; i < kSlotCount; ++i) {
            if (bindings.keys[i] >= 0) {
                pad_tiles.Draw(x, y, bindings.keys[i] % 4, bindings.keys[i] / 4 + 1);
            }
            x += step_x;
            y += step_y;
        }
    }
    DrawProfile(profile, 0.0f, 0.0f);
    guides[0].Draw();
    guides[1].Draw();
}
