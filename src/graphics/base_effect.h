#pragma once

#include "graphics/renderer.h"

struct ID3DXEffect;

// A D3DX effect receives device-loss notifications while it is registered.
class CBaseEffect : public IRestore {
public:
    CBaseEffect();
    ~CBaseEffect();

    bool Create(const void* source, unsigned int size);
    // Release also removes the listener. Destruction alone releases only the COM object.
    void Release();
    virtual void OnDeviceLost();
    virtual void OnDeviceReset();

    ID3DXEffect* effect;

private:
    CBaseEffect(const CBaseEffect&);
    CBaseEffect& operator=(const CBaseEffect&);
};

TH123_SIZE(CBaseEffect, 0x08);
TH123_OFFSET(CBaseEffect, effect, 0x04);
