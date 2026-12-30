#include "input/direct_input.h"
#include <assert.h>
#include <string.h>

// The test owns every COM object. No real device or window is required.
static int shutdown_step;

struct InputSystem : IDirectInput8A {
    STDMETHOD(QueryInterface)(REFIID, void**) { return E_NOINTERFACE; }
    STDMETHOD_(ULONG, AddRef)() { return 1; }
    STDMETHOD_(ULONG, Release)() {
        assert(++shutdown_step == 9);
        assert(!g_DirectInput.mouse && !g_DirectInput.keyboard);
        assert(g_DirectInput.pads.empty() && g_DirectInput.pad_states.empty());
        assert(g_DirectInput.button_counts.empty());
        return 0;
    }
    STDMETHOD(CreateDevice)(REFGUID, IDirectInputDevice8A**, IUnknown*) { return E_NOTIMPL; }
    STDMETHOD(EnumDevices)(DWORD, LPDIENUMDEVICESCALLBACKA, void*, DWORD) { return E_NOTIMPL; }
    STDMETHOD(GetDeviceStatus)(REFGUID) { return E_NOTIMPL; }
    STDMETHOD(RunControlPanel)(HWND, DWORD) { return E_NOTIMPL; }
    STDMETHOD(Initialize)(HINSTANCE, DWORD) { return E_NOTIMPL; }
    STDMETHOD(FindDevice)(REFGUID, LPCSTR, LPGUID) { return E_NOTIMPL; }
    STDMETHOD(EnumDevicesBySemantics)(LPCSTR, LPDIACTIONFORMATA, LPDIENUMDEVICESBYSEMANTICSCBA,
                                      void*, DWORD) { return E_NOTIMPL; }
    STDMETHOD(ConfigureDevices)(LPDICONFIGUREDEVICESCALLBACK, LPDICONFIGUREDEVICESPARAMSA,
                                DWORD, void*) { return E_NOTIMPL; }
};

struct Pad : IDirectInputDevice8A {
    enum Step { kIdle, kPolled, kReacquired };

    Pad() : step(kIdle), poll_result(S_OK), read_result(S_OK), range_result(S_OK),
            polls(0), retries(0), reads(0), ranges(0) {
        memset(&state, 0, sizeof(state));
    }

    STDMETHOD(Poll)() {
        assert(step == kIdle);
        ++polls;
        step = kPolled;
        return poll_result;
    }

    STDMETHOD(Acquire)() {
        assert(step == kPolled && FAILED(poll_result));
        ++retries;
        step = kReacquired;
        return DIERR_INPUTLOST;
    }

    STDMETHOD(GetDeviceState)(DWORD size, void* output) {
        assert(step == (FAILED(poll_result) ? kReacquired : kPolled));
        assert(size == sizeof(state));
        ++reads;
        step = kIdle;
        if (SUCCEEDED(read_result)) {
            memcpy(output, &state, sizeof(state));
        }
        return read_result;
    }

    STDMETHOD(SetProperty)(REFGUID property, LPCDIPROPHEADER header) {
        // DirectInput property IDs are sentinel pointers. Compare their addresses only.
        assert(&property == &DIPROP_RANGE);
        assert(header->dwSize == sizeof(DIPROPRANGE));
        assert(header->dwHeaderSize == sizeof(*header));
        assert(header->dwHow == DIPH_BYID);
        ++ranges;
        memcpy(&range, header, sizeof(range));
        return range_result;
    }

    Step step;
    HRESULT poll_result;
    HRESULT read_result;
    HRESULT range_result;
    int polls;
    int retries;
    int reads;
    int ranges;
    int unacquire_step;
    DIJOYSTATE state;
    DIPROPRANGE range;

    STDMETHOD(QueryInterface)(REFIID, void**) { return E_NOINTERFACE; }
    STDMETHOD_(ULONG, AddRef)() { return 1; }
    STDMETHOD_(ULONG, Release)() {
        assert(++shutdown_step == unacquire_step + 1);
        return 0;
    }
    STDMETHOD(GetCapabilities)(LPDIDEVCAPS) { return E_NOTIMPL; }
    STDMETHOD(EnumObjects)(LPDIENUMDEVICEOBJECTSCALLBACKA, void*, DWORD) { return E_NOTIMPL; }
    STDMETHOD(GetProperty)(REFGUID, LPDIPROPHEADER) { return E_NOTIMPL; }
    STDMETHOD(Unacquire)() {
        assert(++shutdown_step == unacquire_step);
        return S_OK;
    }
    STDMETHOD(GetDeviceData)(DWORD, LPDIDEVICEOBJECTDATA, DWORD*, DWORD) { return E_NOTIMPL; }
    STDMETHOD(SetDataFormat)(LPCDIDATAFORMAT) { return E_NOTIMPL; }
    STDMETHOD(SetEventNotification)(HANDLE) { return E_NOTIMPL; }
    STDMETHOD(SetCooperativeLevel)(HWND, DWORD) { return E_NOTIMPL; }
    STDMETHOD(GetObjectInfo)(LPDIDEVICEOBJECTINSTANCEA, DWORD, DWORD) { return E_NOTIMPL; }
    STDMETHOD(GetDeviceInfo)(LPDIDEVICEINSTANCEA) { return E_NOTIMPL; }
    STDMETHOD(RunControlPanel)(HWND, DWORD) { return E_NOTIMPL; }
    STDMETHOD(Initialize)(HINSTANCE, DWORD, REFGUID) { return E_NOTIMPL; }
    STDMETHOD(CreateEffect)(REFGUID, LPCDIEFFECT, IDirectInputEffect**, IUnknown*) {
        return E_NOTIMPL;
    }
    STDMETHOD(EnumEffects)(LPDIENUMEFFECTSCALLBACKA, void*, DWORD) { return E_NOTIMPL; }
    STDMETHOD(GetEffectInfo)(LPDIEFFECTINFOA, REFGUID) { return E_NOTIMPL; }
    STDMETHOD(GetForceFeedbackState)(DWORD*) { return E_NOTIMPL; }
    STDMETHOD(SendForceFeedbackCommand)(DWORD) { return E_NOTIMPL; }
    STDMETHOD(EnumCreatedEffectObjects)(LPDIENUMCREATEDEFFECTOBJECTSCALLBACK, void*, DWORD) {
        return E_NOTIMPL;
    }
    STDMETHOD(Escape)(LPDIEFFESCAPE) { return E_NOTIMPL; }
    STDMETHOD(SendDeviceData)(DWORD, LPCDIDEVICEOBJECTDATA, DWORD*, DWORD) { return E_NOTIMPL; }
    STDMETHOD(EnumEffectsInFile)(LPCSTR, LPDIENUMEFFECTSINFILECALLBACK, void*, DWORD) {
        return E_NOTIMPL;
    }
    STDMETHOD(WriteEffectToFile)(LPCSTR, DWORD, LPDIFILEEFFECT, DWORD) { return E_NOTIMPL; }
    STDMETHOD(BuildActionMap)(LPDIACTIONFORMATA, LPCSTR, DWORD) { return E_NOTIMPL; }
    STDMETHOD(SetActionMap)(LPDIACTIONFORMATA, LPCSTR, DWORD) { return E_NOTIMPL; }
    STDMETHOD(GetImageInfo)(LPDIDEVICEIMAGEINFOHEADERA) { return E_NOTIMPL; }
};

int main() {
    assert(!g_DirectInput.input && !g_DirectInput.keyboard && !g_DirectInput.mouse);
    assert(g_DirectInput.pads.empty() && g_DirectInput.pad_states.empty());
    assert(g_DirectInput.button_counts.empty());
    InputSystem system;
    Pad first;
    Pad second;
    g_DirectInput.pads.push_back(&first);
    g_DirectInput.pads.push_back(NULL);
    g_DirectInput.pads.push_back(&second);
    for (int i = 0; i < 3; ++i) {
        g_DirectInput.pad_states.push_back(DIJOYSTATE());
    }
    g_DirectInput.pad_count = 3;
    PollGamepads();
    assert(!first.polls && !second.polls);

    g_DirectInput.input = &system;
    g_DirectInput.pad_states[1].lX = 100;
    g_DirectInput.pad_states[2].lX = -800;
    first.state.lX = 700;
    first.state.rgbButtons[31] = 0x80;
    second.poll_result = DIERR_INPUTLOST;
    second.read_result = DIERR_NOTACQUIRED;
    PollGamepads();
    assert(first.polls == 1 && first.reads == 1 && !first.retries);
    assert(second.polls == 1 && second.reads == 1 && second.retries == 1);
    assert(g_DirectInput.Gamepad(0)->lX == 700);
    assert(g_DirectInput.Gamepad(0)->rgbButtons[31] == 0x80);
    assert(g_DirectInput.Gamepad(1)->lX == 100);
    assert(g_DirectInput.Gamepad(2)->lX == -800);

    first.poll_result = S_FALSE;
    second.state.lX = 250;
    second.read_result = S_OK;
    PollGamepads();
    assert(!first.retries && first.reads == 2);
    assert(second.retries == 2 && second.reads == 2);
    assert(g_DirectInput.Gamepad(2)->lX == 250);

    DIDEVICEOBJECTINSTANCEA axis = {};
    axis.dwType = DIDFT_ABSAXIS | DIDFT_MAKEINSTANCE(3);
    assert(SetGamepadRange(&axis, NULL) == DIENUM_CONTINUE);
    assert(first.ranges == 0 && second.ranges == 1);
    assert(second.range.diph.dwObj == axis.dwType);
    assert(second.range.lMin == -1000 && second.range.lMax == 1000);
    second.range_result = DIERR_UNSUPPORTED;
    assert(SetGamepadRange(&axis, NULL) == DIENUM_STOP);

    Pad mouse;
    Pad keyboard;
    mouse.unacquire_step = 1;
    keyboard.unacquire_step = 3;
    first.unacquire_step = 5;
    second.unacquire_step = 7;
    g_DirectInput.mouse = &mouse;
    g_DirectInput.keyboard = &keyboard;
    g_DirectInput.button_counts.resize(3);
    g_DirectInput.button_counts[0] = 12;
    g_DirectInput.button_counts[2] = 8;
    g_DirectInput.button_counts.reserve(8);
    assert(g_DirectInput.button_counts.size() == 3);
    assert(g_DirectInput.button_counts[0] == 12 && !g_DirectInput.button_counts[1]);
    assert(g_DirectInput.button_counts[2] == 8);
    ShutdownDirectInput();
    assert(!g_DirectInput.input && shutdown_step == 9);
    assert(g_DirectInput.pad_count == 3);
    // The exit handler repeats shutdown, even after explicit application cleanup.
    ShutdownDirectInput();
    assert(shutdown_step == 9);
    return 0;
}
