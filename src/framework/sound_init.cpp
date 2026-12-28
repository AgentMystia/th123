#include "sound/device_init.h"

#include "sound/direct_sound.h"

bool __stdcall InitializeSound(HWND window, DWORD flags) {
    if (FAILED(CoCreateInstance(CLSID_DirectSound8, 0, CLSCTX_INPROC, IID_IDirectSound8,
                                reinterpret_cast<void**>(&g_SoundDevice)))) {
        MessageBoxA(0, "DirectSoundオブジェクトの作成に失敗", "DSound-Error", MB_OK);
        return false;
    }
    if (FAILED(g_SoundDevice->Initialize(0))) {
        MessageBoxA(0, "DirectSoundオブジェクトの初期化に失敗", "DSound-Error", MB_OK);
        return false;
    }
    if (FAILED(g_SoundDevice->SetCooperativeLevel(window, DSSCL_PRIORITY)) &&
        FAILED(g_SoundDevice->SetCooperativeLevel(window, DSSCL_NORMAL))) {
        MessageBoxA(0, "協調レベルの設定に失敗", "DSound-Error", MB_OK);
        return false;
    }

    // The device reports its capabilities before the primary buffer is requested.
    DSCAPS caps = {};
    caps.dwSize = sizeof(caps);
    g_SoundDevice->GetCaps(&caps);

    DSBUFFERDESC desc = {};
    desc.dwSize = sizeof(desc);
    const DWORD primary = DSBCAPS_PRIMARYBUFFER | DSBCAPS_LOCSOFTWARE;
    if (flags & kUse3DListener) {
        desc.dwFlags = primary | DSBCAPS_CTRL3D;
    } else {
        desc.dwFlags = primary;
    }
    if (FAILED(g_SoundDevice->CreateSoundBuffer(&desc, &g_Primary, 0))) {
        MessageBoxA(0, "プライマリサウンドバッファの生成に失敗", "DSound-Error", MB_OK);
        return false;
    }
    if (flags & kUse3DListener) {
        if (FAILED(g_Primary->QueryInterface(IID_IDirectSound3DListener8,
                                              reinterpret_cast<void**>(&g_Listener)))) {
            MessageBoxA(0, "リスナの生成に失敗", "DSound-Error", MB_OK);
            return false;
        }
        // The listener keeps the primary buffer alive.
        g_Primary->Release();
    }
    g_Primary->Play(0, 0, DSBPLAY_LOOPING);
    return true;
}
