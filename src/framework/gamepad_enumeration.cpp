#include "input/direct_input.h"

// VC8 emits one checked end-iterator lookup, then shares the back() helper.
typedef std::vector<IDirectInputDevice8A*> Pads;
template __declspec(noinline) Pads::reference Pads::back();

// During an insertion into an existing state array, VC8 moves the suffix
// before filling the gap. Keep this checked backward move in its own function.
template __declspec(noinline) DIJOYSTATE* std::_Move_backward_opt(
    DIJOYSTATE*, DIJOYSTATE*, DIJOYSTATE*, std::random_access_iterator_tag,
    std::_Undefined_move_tag, std::_Range_checked_iterator_tag);

static BOOL CALLBACK AddGamepad(const DIDEVICEINSTANCEA* instance, void*) {
    if (!g_DirectInput.input) {
        return DIENUM_STOP;
    }
    // Reserve a slot before creating the device. A failure stops enumeration.
    g_DirectInput.pads.push_back(NULL);
    Pads::iterator slot = g_DirectInput.pads.end() - 1;
    HRESULT status = g_DirectInput.input->CreateDevice(
        instance->guidInstance, &*slot, NULL);
    if (FAILED(status)) {
        g_DirectInput.pads.pop_back();
        return DIENUM_STOP;
    }
    g_DirectInput.pads.back()->SetDataFormat(&c_dfDIJoystick);
    g_DirectInput.pads.back()->SetCooperativeLevel(
        g_DirectInput.window, DISCL_EXCLUSIVE | DISCL_FOREGROUND);
    DIDEVCAPS caps;
    caps.dwSize = sizeof(caps);
    g_DirectInput.pads.back()->GetCapabilities(&caps);
    g_DirectInput.button_counts.push_back(caps.dwButtons);
    g_DirectInput.pads.back()->EnumObjects(SetGamepadRange, NULL, DIDFT_AXIS);
    return DIENUM_CONTINUE;
}

bool InitializeGamepads() {
    if (g_DirectInput.input) {
        if (FAILED(g_DirectInput.input->EnumDevices(
                DI8DEVCLASS_GAMECTRL, AddGamepad, NULL, DIEDFL_ATTACHEDONLY))) {
            MessageBoxA(g_DirectInput.window, "デバイスの列挙に失敗", "DInput-Error", MB_OK);
            return false;
        }
        // The original narrows the device count to one byte.
        g_DirectInput.pad_count = static_cast<unsigned char>(g_DirectInput.pads.size());
        DIJOYSTATE initial;
        memset(&initial, 0, sizeof(initial));
        g_DirectInput.pad_states.assign(g_DirectInput.pad_count, initial);
    }
    return true;
}
