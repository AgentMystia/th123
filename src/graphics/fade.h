#pragma once

#include "graphics/renderer.h"

struct IFade {
    virtual bool Initialize() = 0;
    virtual void Shutdown() = 0;
    virtual bool Update() = 0;
    virtual bool FadeOut() = 0;
    virtual bool Draw() = 0;
};

class CFade : public IFade {
public:
    virtual bool Initialize();
    virtual void Shutdown();
    virtual bool Update();
    // Advance toward full opacity, mirroring a fade already in progress.
    virtual bool FadeOut();
    virtual bool Draw();

    enum { kOpaqueFrame = 60, kEndFrame = 2 * kOpaqueFrame };

    D3DCOLOR color;
    int frame;
};

TH123_SIZE(CFade, 0x0c);
TH123_OFFSET(CFade, frame, 0x08);
