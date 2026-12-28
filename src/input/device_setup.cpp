#include "input/direct_input.h"

static void InputError(const char* message) {
    MessageBoxA(g_DirectInput.window, message, "DInput-Error", MB_OK);
}

bool __stdcall InitializeDirectInput(HWND window, HINSTANCE instance) {
    if (g_DirectInput.input) {
        return true;
    }

    g_DirectInput.window = window;
    HRESULT status = CoCreateInstance(CLSID_DirectInput8, NULL, CLSCTX_ALL, IID_IDirectInput8A,
                                      reinterpret_cast<void**>(&g_DirectInput.input));
    if (FAILED(status)) {
        InputError("DirectInputオブジェクトの作成に失敗#0");
        return false;
    }

    if (FAILED(g_DirectInput.input->Initialize(instance, DIRECTINPUT_VERSION))) {
        InputError("DirectInputオブジェクトの作成に失敗#1");
        return false;
    }
    return true;
}

bool InitializeKeyboard() {
    if (g_DirectInput.keyboard) {
        return true;
    }
    HRESULT status = g_DirectInput.input->CreateDevice(
        GUID_SysKeyboard, &g_DirectInput.keyboard, NULL);
    if (FAILED(status)) {
        InputError("キーボードの初期化に失敗");
        return false;
    }
    if (FAILED(g_DirectInput.keyboard->SetDataFormat(&c_dfDIKeyboard))) {
        InputError("データフォーマットの設定に失敗");
        return false;
    }
    DWORD flags = DISCL_NONEXCLUSIVE | DISCL_FOREGROUND | DISCL_NOWINKEY;
    if (FAILED(g_DirectInput.keyboard->SetCooperativeLevel(g_DirectInput.window, flags))) {
        InputError("協調レベルの設定に失敗");
        return false;
    }
    g_DirectInput.keyboard->Acquire();
    return true;
}

bool InitializeMouse() {
    if (g_DirectInput.mouse) {
        return true;
    }
    if (FAILED(g_DirectInput.input->CreateDevice(GUID_SysMouse, &g_DirectInput.mouse, NULL))) {
        InputError("マウスの初期化に失敗");
        return false;
    }
    if (FAILED(g_DirectInput.mouse->SetDataFormat(&c_dfDIMouse2))) {
        InputError("データフォーマットの設定に失敗");
        return false;
    }
    DWORD flags = DISCL_NONEXCLUSIVE | DISCL_FOREGROUND;
    if (FAILED(g_DirectInput.mouse->SetCooperativeLevel(g_DirectInput.window, flags))) {
        InputError("協調レベルの設定に失敗");
        return false;
    }

    DIPROPDWORD mode;
    mode.diph.dwSize = sizeof(mode);
    mode.diph.dwHeaderSize = sizeof(mode.diph);
    mode.diph.dwObj = 0;
    mode.diph.dwHow = DIPH_DEVICE;
    mode.dwData = DIPROPAXISMODE_REL;
    if (FAILED(g_DirectInput.mouse->SetProperty(DIPROP_AXISMODE, &mode.diph))) {
        InputError("プロパティの設定に失敗");
        return false;
    }
    g_DirectInput.mouse->Acquire();
    return true;
}
