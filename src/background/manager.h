#pragma once

#include "core/vector.h"
#include "core/worker_thread.h"
#include "graphics/base_effect.h"
#include "layout.h"

#include <list>

class BackgroundBase;
class CEffectSprite;

struct StageRequest {
    int stage;
    float opacity_step;
};

struct OverlayVertex {
    float x;
    float y;
    float z;
    float rhw;
    D3DCOLOR color;
    float u0;
    float v0;
    float u1;
    float v1;
};

class BackgroundManager {
public:
    typedef std::list<BackgroundBase*> Layers;

    BackgroundManager();
    ~BackgroundManager();

    void Reset();
    void ChangeStage(int stage, int fade_frames, bool asynchronous);
    void Update();
    void DrawBack();
    void DrawMiddle();
    void DrawFront();
    void TransformShadow(CEffectSprite& sprite);

    std::list<StageRequest> requests;
    bool running;
    WorkerThread loader;
    WorkerThread disposer;
    HANDLE load_ready;
    HANDLE release_ready;
    // The loader appends new layers. The update pass moves hidden
    // layers to the disposer, which owns them until deletion.
    Layers layers;
    Layers retiring;
    CBaseEffect overlay;
    OverlayVertex vertices[4];
    TextureHandle textures[2];
    float u[2];
    float v[2];
    unsigned char unknown_f0[8];
    // 255 disables the full-screen overlay.
    unsigned char visibility;
    int visibility_delta;
    Vec3 tint;
    Vec2 offset;
    int frame;

private:
    void DrawOverlay();
    void LoadStage(int stage, float opacity_step);
    void LoadLoop();
    void ReleaseLoop();
    static DWORD WINAPI LoaderMain(void* data);
    static DWORD WINAPI ReleaserMain(void* data);

    BackgroundManager(const BackgroundManager&);
    BackgroundManager& operator=(const BackgroundManager&);
};

TH123_SIZE(BackgroundManager, 0x118);
TH123_SIZE(StageRequest, 0x08);
TH123_SIZE(OverlayVertex, 0x24);
TH123_OFFSET(BackgroundManager, requests, 0x00);
TH123_OFFSET(BackgroundManager, layers, 0x28);
TH123_OFFSET(BackgroundManager, retiring, 0x34);
TH123_OFFSET(BackgroundManager, overlay, 0x40);
TH123_OFFSET(BackgroundManager, vertices, 0x48);
TH123_OFFSET(BackgroundManager, textures, 0xd8);
TH123_OFFSET(BackgroundManager, visibility, 0xf8);
TH123_OFFSET(BackgroundManager, tint, 0x100);
TH123_OFFSET(BackgroundManager, offset, 0x10c);
TH123_OFFSET(BackgroundManager, frame, 0x114);

extern BackgroundManager* g_BackgroundManager;
extern unsigned char g_StageId;
