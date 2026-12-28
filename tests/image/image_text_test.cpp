// Route the real GDI text renderer to an in-memory level-zero texture.
#define CINTERFACE
#include "../graphics/device_log.h"
#include "../graphics/effect_api.h"
#include "input/font.h"
#include "io/system.h"

#include <assert.h>
#include <string.h>

CSystem g_System;

// The graphics object also contains effect setup, unused by the upload path.
void __stdcall GraphicsDevice::Unregister(IRestore*) {
    assert(false);
}

HRESULT WINAPI D3DXCreateEffect(IDirect3DDevice9*, const void*, UINT, const D3DXMACRO*,
                                ID3DXInclude*, DWORD, ID3DXEffectPool*, ID3DXEffect**,
                                ID3DXBuffer**) {
    assert(false);
    return E_NOTIMPL;
}

static const unsigned kSide = 96;
static const unsigned kStride = 104;
static unsigned pixels[kStride * kSide];
static IDirect3DTexture9 atlas;
static HRESULT create_result;
static HRESULT lock_result;
static UINT width;
static UINT height;
static int creates;
static int locks;
static int unlocks;
static int releases;

extern "C" HRESULT WINAPI D3DXCreateTexture(IDirect3DDevice9* device, UINT w, UINT h,
                                            UINT levels, DWORD usage, D3DFORMAT format,
                                            D3DPOOL pool, IDirect3DTexture9** result) {
    assert(device == g_GraphicsDevice.device && levels == 1 && !usage);
    assert(format == D3DFMT_A8R8G8B8 && pool == D3DPOOL_MANAGED);
    assert(result && !*result && w <= kSide && h <= kSide);
    width = w;
    height = h;
    ++creates;
    if (SUCCEEDED(create_result)) {
        *result = &atlas;
    }
    return create_result;
}

static HRESULT WINAPI Lock(IDirect3DTexture9* image, UINT level, D3DLOCKED_RECT* region,
                           const RECT* rect, DWORD flags) {
    assert(image == &atlas && !level && !rect && !flags);
    ++locks;
    region->Pitch = kStride * sizeof(unsigned);
    region->pBits = pixels;
    return lock_result;
}

static HRESULT WINAPI Unlock(IDirect3DTexture9* image, UINT level) {
    assert(image == &atlas && !level);
    ++unlocks;
    return D3D_OK;
}

static ULONG WINAPI Release(IDirect3DTexture9* image) {
    assert(image == &atlas);
    ++releases;
    return 0;
}

static void CheckEmptyText(CFont& font) {
    // The original clears a contiguous rectangle, without including row padding.
    int measured_width = -1, measured_height = -1;
    memset(pixels, 0xff, sizeof(pixels));
    TextureHandle id = g_TextureManager.CreateText("", &font, 64, kSide,
                                                   &measured_width, &measured_height);
    assert(id && width == 64 && height == kSide);
    assert(measured_width == 0 && measured_height == 0);
    assert(font.pixels == pixels && font.destination == pixels);
    assert(font.width == 64 && font.height == kSide && font.stride == kStride);
    for (unsigned int i = 0; i < kSide * kStride; ++i) {
        assert(pixels[i] == (i < 64 * kSide ? 0 : 0xffffffff));
    }
    assert(creates == 1 && locks == 1 && unlocks == 1);
    assert(*g_TextureManager.handles.Lookup(id) == &atlas);
    assert(g_TextureManager.Release(id));
    assert(!g_TextureManager.handles.Lookup(id) && releases == 1);
}

static void CheckGlyph(CFont& font, unsigned int w, unsigned int h) {
    int measured_width = 0, measured_height = 0;
    g_GraphicsDevice.caps.TextureCaps = D3DPTEXTURECAPS_SQUAREONLY;
    memset(pixels, 0, sizeof(pixels));
    TextureHandle id = g_TextureManager.CreateText("W", &font, w, h,
                                                   &measured_width, &measured_height);
    assert(id && width == kSide && height == kSide);
    assert(font.width == kSide && font.height == kSide && font.stride == kStride);
    assert(measured_width > 0 && measured_width < font.width);
    assert(measured_height > 0 && measured_height < font.height);
    int covered = 0;
    for (unsigned y = 0; y < kSide; ++y) {
        for (unsigned x = 0; x < kStride; ++x) {
            if (pixels[y * kStride + x]) {
                assert(x < kSide);
                ++covered;
            }
        }
    }
    assert(covered > 0 && g_TextureManager.Release(id));
}

static void CheckFailures(CFont& font) {
    assert(creates == 3 && locks == 3 && unlocks == 3 && releases == 3);
    create_result = E_FAIL;
    assert(!g_TextureManager.CreateText("W", &font, 64, 64, 0, 0));
    assert(creates == 4 && locks == 3 && unlocks == 3);
    create_result = D3D_OK;
    lock_result = D3DERR_INVALIDCALL;
    assert(!g_TextureManager.CreateText("W", &font, 64, 64, 0, 0));
    assert(creates == 5 && locks == 4 && unlocks == 3);
    // On a failed lock only the handle is retired. The test image has static storage.
    assert(releases == 3 && g_TextureManager.handles.storage.size() == 1);
    assert(g_TextureManager.handles.free_slots.size() == 1);
}

int main() {
    AttachDevice();
    IDirect3DTexture9Vtbl api = {};
    api.LockRect = Lock;
    api.UnlockRect = Unlock;
    api.Release = Release;
    atlas.lpVtbl = &api;
    FontStyle style;
    strcpy_s(style.face, "Arial");
    style.height = 24;
    style.margin_x = 6;
    style.margin_y = 8;
    style.red_top = style.red_bottom = 255;
    style.green_top = style.green_bottom = 100;
    style.blue_top = style.blue_bottom = 30;
    CFont font;
    font.SetStyle(style);
    CheckEmptyText(font);
    CheckGlyph(font, 48, kSide);
    CheckGlyph(font, kSide, 48);
    CheckFailures(font);
    return 0;
}
