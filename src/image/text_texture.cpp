#include "graphics/texture.h"
#include "graphics/device.h"
#include "core/handle_manager_impl.h"
#include "input/font.h"

#pragma warning(push)
#pragma warning(disable: 4819)
#include <d3dx9.h>
#pragma warning(pop)

#include <cstring>

typedef CHandleManager<IDirect3DTexture9*> TexturePool;

// A recycled slot may still contain the old texture pointer.
static __forceinline IDirect3DTexture9** Reserve(TexturePool& pool, TextureHandle& texture) {
    IDirect3DTexture9** slot = pool.Allocate(&texture);
    *slot = 0;
    return slot;
}

static HRESULT __stdcall RenderText(IDirect3DTexture9** image, const char* text, CFont* font,
                                    unsigned int height, unsigned int width,
                                    int* text_width, int* text_height) {
    if (g_GraphicsDevice.caps.TextureCaps & D3DPTEXTURECAPS_SQUAREONLY) {
        if (width < height) {
            width = height;
        } else {
            height = width;
        }
    }

    EnterCriticalSection(&g_GraphicsDevice.lock.section);
    HRESULT result = D3DXCreateTexture(g_GraphicsDevice.device, width, height, 1, 0,
                                       D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, image);
    LeaveCriticalSection(&g_GraphicsDevice.lock.section);
    if (FAILED(result)) {
        return result;
    }

    EnterCriticalSection(&g_GraphicsDevice.lock.section);
    __declspec(align(8)) D3DLOCKED_RECT rect;
    result = (*image)->LockRect(0, &rect, 0, 0);
    if (result == D3D_OK) {
        // The clear is contiguous. The glyph rasterizer uses the actual pitch in pixels.
        std::memset(rect.pBits, 0, width * height * 4);
        font->pixels = font->destination = static_cast<unsigned int*>(rect.pBits);
        font->stride = rect.Pitch / 4;
        font->width = width;
        font->height = height;
        font->Draw(text, text_width, text_height);
        (*image)->UnlockRect(0);
    }
    LeaveCriticalSection(&g_GraphicsDevice.lock.section);
    return result;
}

TextureHandle CTextureManager::CreateText(const char* text, CFont* font, unsigned int width,
                                          unsigned int height, int* text_width, int* text_height) {
    TextureHandle texture;
    IDirect3DTexture9** slot = Reserve(handles, texture);
    if (FAILED(RenderText(slot, text, font, height, width, text_width, text_height))) {
        // This path recycles the slot even if the texture was created before LockRect failed.
        handles.Free(texture);
        return 0;
    }
    return texture;
}

// The pool is shared with texture_size.cpp. Both LTCG groups need the same vector::at ABI.
template IDirect3DTexture9** TexturePool::Lookup(ResourceHandle);
