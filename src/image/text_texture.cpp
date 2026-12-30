#include "image/texture_upload.h"
#include "input/font.h"

#include <cstring>

static HRESULT __stdcall RenderText(IDirect3DTexture9** image, const char* text, CFont* font,
                                    unsigned int height, unsigned int width,
                                    int* text_width, int* text_height) {
    SquareOnly(width, height);
    HRESULT result = AllocateTexture(width, height, 1, D3DFMT_A8R8G8B8, image);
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
