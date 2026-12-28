#include "input/input_manager.h"
#include "input/direct_input.h"
#include <stdlib.h>
#include <string.h>

CInputManager::CInputManager() {
    Clear();
    memset(&bindings, 0, sizeof(bindings));
}

CInputManager::~CInputManager() {}

void CInputManager::SetBindings(const InputBindings& config) {
    bindings = config;
    if (bindings.device >= g_DirectInput.pad_count) {
        memset(&bindings, 0, sizeof(bindings));
        bindings.device = kNoDevice;
    }
}

static inline void HoldNegative(int& count) {
    if (count > 0) {
        count = 0;
    }
    --count;
}

static inline void HoldPositive(int& count) {
    if (count < 0) {
        count = 0;
    }
    ++count;
}

static inline void UpdateStick(int& count, long value) {
    if (value < -kStickDeadZone) {
        HoldNegative(count);
    } else if (value > kStickDeadZone) {
        HoldPositive(count);
    } else {
        count = 0;
    }
}

static __forceinline void UpdateKeys(int& count, const int& negative, const int& positive) {
    if (negative >= 0 && positive >= 0) {
        if (g_DirectInput.keyboard_state.KeyDown(static_cast<unsigned char>(negative))) {
            HoldNegative(count);
        } else if (g_DirectInput.keyboard_state.KeyDown(static_cast<unsigned char>(positive))) {
            HoldPositive(count);
        } else {
            count = 0;
        }
    }
}

void CInputManager::Update() {
    if (bindings.device >= 0) {
        const DIJOYSTATE* pad = g_DirectInput.Gamepad(bindings.device);
        if (pad) {
            UpdateStick(held.horizontal, pad->lX);
            UpdateStick(held.vertical, pad->lY);
            for (int i = 0; i < kInputButtonCount; ++i) {
                if (bindings.keys[kFirstButtonBinding + i] >= 0) {
                    if (pad->rgbButtons[bindings.keys[kFirstButtonBinding + i]]) {
                        ++held.buttons[i];
                    } else {
                        held.buttons[i] = 0;
                    }
                }
            }
        }
    } else if (bindings.device == kKeyboardDevice) {
        UpdateKeys(held.horizontal, bindings.keys[kBindLeft], bindings.keys[kBindRight]);
        UpdateKeys(held.vertical, bindings.keys[kBindUp], bindings.keys[kBindDown]);
        for (int i = 0; i < kInputButtonCount; ++i) {
            if (bindings.keys[kFirstButtonBinding + i] >= 0) {
                unsigned char key =
                    static_cast<unsigned char>(bindings.keys[kFirstButtonBinding + i]);
                if (g_DirectInput.keyboard_state.KeyDown(key)) {
                    ++held.buttons[i];
                } else {
                    held.buttons[i] = 0;
                }
            }
        }
    } else {
        Clear();
    }
}

void CInputManager::Clear() {
    memset(&held, 0, sizeof(held));
}

void CInputManagerCluster::Update() {
    Clear();
    // Ties keep the earlier source. The last winning axis or button chooses the
    // active device, which survives frames with no input.
    for (size_t i = 0; i < sources.size(); ++i) {
        if (abs(held.horizontal) < abs(Source(i).held.horizontal)) {
            held.horizontal = Source(i).held.horizontal;
            active_device = Source(i).bindings.device;
        }
        if (abs(held.vertical) < abs(Source(i).held.vertical)) {
            held.vertical = Source(i).held.vertical;
            active_device = Source(i).bindings.device;
        }
        for (int j = 0; j < kInputButtonCount; ++j) {
            if (held.buttons[j] < Source(i).held.buttons[j]) {
                active_device = Source(i).bindings.device;
                held.buttons[j] = Source(i).held.buttons[j];
            }
        }
    }
}

signed char CInputManagerCluster::ActiveDevice() const {
    return active_device;
}
