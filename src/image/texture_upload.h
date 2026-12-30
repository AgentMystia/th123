#pragma once

#include "graphics/texture.h"
#include "graphics/device.h"

#pragma warning(push)
#pragma warning(disable: 4819)
#include <d3dx9.h>
#pragma warning(pop)

#include "core/handle_manager_impl.h"

typedef CHandleManager<IDirect3DTexture9*> TexturePool;

// A recycled slot may still contain the old texture pointer.
static __forceinline IDirect3DTexture9** Reserve(TexturePool& pool, TextureHandle& texture) {
    IDirect3DTexture9** slot = pool.Allocate(&texture);
    *slot = 0;
    return slot;
}

static __forceinline void SquareOnly(unsigned int& width, unsigned int& height) {
    if (g_GraphicsDevice.caps.TextureCaps & D3DPTEXTURECAPS_SQUAREONLY) {
        if (width < height) {
            width = height;
        } else {
            height = width;
        }
    }
}

static __forceinline HRESULT AllocateTexture(unsigned int width, unsigned int height,
                                             unsigned int levels, D3DFORMAT format,
                                             IDirect3DTexture9** image) {
    EnterCriticalSection(&g_GraphicsDevice.lock.section);
    HRESULT result = D3DXCreateTexture(g_GraphicsDevice.device, width, height, levels, 0,
                                       format, D3DPOOL_MANAGED, image);
    LeaveCriticalSection(&g_GraphicsDevice.lock.section);
    return result;
}

class CBitmapData;

// Keep the Direct3D upload interface private to the texture manager.
class CTextureManager::Upload {
public:
    static HRESULT __stdcall LoadTexture(IDirect3DTexture9** image, const char* path,
                                         unsigned int* width, unsigned int* height);
    static HRESULT __stdcall RenderText(IDirect3DTexture9** image, const char* text, CFont* font,
                                        unsigned int height, unsigned int width,
                                        int* text_width, int* text_height);

private:
    static HRESULT __stdcall CreateTexture(unsigned int width, unsigned int height,
                                           unsigned int levels, D3DFORMAT format,
                                           IDirect3DTexture9** image);
    static HRESULT __stdcall LoadDDS(IDirect3DTexture9** image, const char* path,
                                     unsigned int* width, unsigned int* height);
    static void __stdcall CopyPixels(const CBitmapData& bitmap, void* pixels,
                                     unsigned char depth, unsigned int pitch);
};
