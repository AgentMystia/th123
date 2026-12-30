#pragma once

#include "input/direct_input.h"
#include "input/ime.h"
#include "io/system.h"
#include <assert.h>
#include <string.h>

// The fake device identifies the SDK format by address alone.
const DIDATAFORMAT c_dfDIJoystick = {};

static int input_step;
static IDirectInput8A adapter;
static IDirectInputDevice8A pads[2];
static unsigned pad_step;
static unsigned released_pads;
static ULONG STDMETHODCALLTYPE ReleaseInput(IDirectInput8A* input);

static HRESULT WINAPI SetPadFormat(IDirectInputDevice8A* pad, LPCDIDATAFORMAT format) {
    assert(pad == &pads[g_DirectInput.pads.size() - 1] && ++pad_step == 1);
    assert(format == &c_dfDIJoystick);
    return DI_OK;
}

static HRESULT WINAPI SetPadMode(IDirectInputDevice8A* pad, HWND window, DWORD mode) {
    assert(pad == &pads[g_DirectInput.pads.size() - 1] && ++pad_step == 2);
    assert(window == g_Application.window);
    assert(mode == (DISCL_EXCLUSIVE | DISCL_FOREGROUND));
    return DI_OK;
}

static HRESULT WINAPI GetPadCaps(IDirectInputDevice8A* pad, LPDIDEVCAPS caps) {
    assert(pad == &pads[g_DirectInput.pads.size() - 1] && ++pad_step == 3);
    assert(caps->dwSize == sizeof(*caps));
    caps->dwButtons = pad == pads ? 6 : 12;
    return DI_OK;
}

static HRESULT WINAPI SetPadRange(IDirectInputDevice8A* pad, REFGUID property,
                                  LPCDIPROPHEADER header) {
    assert(pad == &pads[g_DirectInput.pads.size() - 1] && ++pad_step == 5);
    assert(&property == &DIPROP_RANGE && header->dwHow == DIPH_BYID);
    assert(header->dwObj == DIDFT_ABSAXIS && header->dwSize == sizeof(DIPROPRANGE));
    const DIPROPRANGE* range = reinterpret_cast<const DIPROPRANGE*>(header);
    assert(range->lMin == -1000 && range->lMax == 1000);
    return DI_OK;
}

static HRESULT WINAPI ListAxes(IDirectInputDevice8A* pad, LPDIENUMDEVICEOBJECTSCALLBACKA enumerate,
                               void* context, DWORD flags) {
    assert(pad == &pads[g_DirectInput.pads.size() - 1] && ++pad_step == 4);
    assert(!context && flags == DIDFT_AXIS);
    DIDEVICEOBJECTINSTANCEA axis = {};
    axis.dwType = DIDFT_ABSAXIS;
    assert(enumerate(&axis, context) == DIENUM_CONTINUE);
    return DI_OK;
}

static HRESULT WINAPI UnacquirePad(IDirectInputDevice8A* pad) {
    assert(pad == &pads[released_pads]);
    return DI_OK;
}

static ULONG WINAPI ReleasePad(IDirectInputDevice8A* pad) {
    assert(pad == &pads[released_pads++]);
    return 0;
}

static HRESULT WINAPI PollPad(IDirectInputDevice8A* pad) {
    assert(pad == pads || pad == pads + 1);
    return DI_OK;
}

static HRESULT WINAPI ReadPad(IDirectInputDevice8A* pad, DWORD size, void* data) {
    assert(size == sizeof(DIJOYSTATE));
    assert(data == &g_DirectInput.pad_states[pad - pads]);
    static_cast<DIJOYSTATE*>(data)->lX = pad == pads ? 11 : 12;
    return DI_OK;
}

static HRESULT WINAPI CreatePad(IDirectInput8A* input, REFGUID id,
                                IDirectInputDevice8A** device, IUnknown* outer) {
    assert(input == &adapter && !outer && !*device);
    assert(g_DirectInput.pads.size() == id.Data1 + 1);
    if (id.Data1 == 2) {
        return DIERR_DEVICENOTREG;
    }
    static IDirectInputDevice8AVtbl methods;
    methods.Poll = PollPad;
    methods.GetDeviceState = ReadPad;
    methods.SetDataFormat = SetPadFormat;
    methods.SetCooperativeLevel = SetPadMode;
    methods.GetCapabilities = GetPadCaps;
    methods.EnumObjects = ListAxes;
    methods.SetProperty = SetPadRange;
    methods.Unacquire = UnacquirePad;
    methods.Release = ReleasePad;
    pads[id.Data1].lpVtbl = &methods;
    *device = &pads[id.Data1];
    return DI_OK;
}

static HRESULT WINAPI ListPads(IDirectInput8A* input, DWORD type, LPDIENUMDEVICESCALLBACKA enumerate,
                               void* context, DWORD flags) {
    assert(input == &adapter && type == DI8DEVCLASS_GAMECTRL && ++input_step == 3);
    assert(!context && flags == DIEDFL_ATTACHEDONLY);
    DIDEVICEINSTANCEA instance = {};
    for (unsigned i = 0; i < 2; ++i) {
        instance.guidInstance.Data1 = i;
        pad_step = 0;
        assert(enumerate(&instance, context) == DIENUM_CONTINUE && pad_step == 5);
    }
    // A failed CreateDevice rolls back its slot and stops this enumeration.
    instance.guidInstance.Data1 = 2;
    assert(enumerate(&instance, context) == DIENUM_STOP);
    assert(g_DirectInput.pads.size() == 2 && g_DirectInput.button_counts.size() == 2);
    assert(g_DirectInput.button_counts[0] == 6 && g_DirectInput.button_counts[1] == 12);
    return DI_OK;
}

bool __stdcall InitializeDirectInput(HWND window, HINSTANCE instance) {
    assert(window == g_Application.window && instance == g_Application.instance);
    assert(renderer_ready && ++input_step == 1);
    static IDirectInput8AVtbl methods;
    methods.EnumDevices = ListPads;
    methods.CreateDevice = CreatePad;
    methods.Release = ReleaseInput;
    adapter.lpVtbl = &methods;
    g_DirectInput.window = window;
    g_DirectInput.input = &adapter;
    return true;
}

bool InitializeKeyboard() { return ++input_step == 2; }

bool InitializeMouse() {
    assert(++input_step == 4);
    assert(g_DirectInput.pad_count == 2 && g_DirectInput.pad_states.size() == 2);
    DIJOYSTATE idle = {};
    assert(!memcmp(&idle, &g_DirectInput.pad_states[0], sizeof(idle)));
    assert(!memcmp(&idle, &g_DirectInput.pad_states[1], sizeof(idle)));
    // The optional mouse is allowed to fail.
    return false;
}

extern "C" HIMC WINAPI ImmGetContext(HWND window) {
    assert(window == g_System.window && window == GetDesktopWindow());
    return reinterpret_cast<HIMC>(&g_Ime);
}

extern "C" BOOL WINAPI ImmSetCandidateWindow(HIMC context, LPCANDIDATEFORM form) {
    assert(++input_step == 5 && context == g_Ime.context && context == reinterpret_cast<HIMC>(&g_Ime));
    RECT bounds;
    assert(GetWindowRect(g_System.window, &bounds));
    assert(form->dwIndex == 0 && form->dwStyle == CFS_EXCLUDE);
    assert(!form->rcArea.left && !form->rcArea.top);
    assert(form->rcArea.right == bounds.right - bounds.left);
    assert(form->rcArea.bottom == bounds.bottom - bounds.top);
    return TRUE;
}
