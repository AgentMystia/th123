#include "image/texture_upload.h"
#include "image/copy_pixels.h"
#include "io/resource_reader.h"
#include "framework/asset_mode.h"
#include "texture/bitmap.h"
#include "texture/palette.h"

#pragma warning(push)
#pragma warning(disable: 4819)
#include <ddraw.h>
#pragma warning(pop)

#include <cstdio>
#include <cstring>

extern int g_MipLevels;
extern int g_BaseMip;

static __forceinline HRESULT CreateManagedTexture(unsigned int height, unsigned int width,
                                                 unsigned int levels, D3DFORMAT format,
                                                 IDirect3DTexture9** image) {
    SquareOnly(width, height);
    return AllocateTexture(width, height, levels, format, image);
}

static HRESULT __stdcall CreateTexture(unsigned int width, unsigned int height, unsigned int levels,
                                      D3DFORMAT format, IDirect3DTexture9** image) {
    return CreateManagedTexture(height, width, levels, format, image);
}

static HRESULT __stdcall LoadDDS(IDirect3DTexture9** image, const char* path,
                                 unsigned int* width, unsigned int* height) {
    ScopedResource input;
    if (!input.Open(path)) {
        return D3DERR_INVALIDCALL;
    }

    DWORD signature;
    input.reader->Read(&signature, sizeof(signature));
    if (signature != MAKEFOURCC('D', 'D', 'S', ' ')) {
        return D3DERR_INVALIDCALL;
    }
    DDSURFACEDESC2 descriptor;
    input.reader->Read(&descriptor, sizeof(descriptor));
    if (descriptor.ddsCaps.dwCaps2 & DDSCAPS2_CUBEMAP) {
        return D3DERR_INVALIDCALL;
    }

    D3DFORMAT format;
    switch (descriptor.ddpfPixelFormat.dwFourCC) {
    case D3DFMT_DXT1: format = D3DFMT_DXT1; break;
    case D3DFMT_DXT2: format = D3DFMT_DXT2; break;
    case D3DFMT_DXT3: format = D3DFMT_DXT3; break;
    case D3DFMT_DXT4: format = D3DFMT_DXT4; break;
    case D3DFMT_DXT5: format = D3DFMT_DXT5; break;
    default: return D3DERR_INVALIDCALL;
    }

    unsigned int w = descriptor.dwWidth;
    unsigned int h = descriptor.dwHeight;
    unsigned int levels = descriptor.dwMipMapCount == 0 ? 1 : descriptor.dwMipMapCount;
    IDirect3DTexture9* texture;
    HRESULT result = CreateTexture(w, h, levels, format, &texture);
    if (FAILED(result)) {
        std::printf("failed\n");
        return result;
    }

    // The pitch flag selects the DXT block calculation. Only the linear-size
    // path takes the byte count directly from the header.
    unsigned int bytes;
    if (descriptor.dwFlags & DDSD_PITCH) {
        if (format == D3DFMT_DXT1) {
            bytes = max(1U, w >> 2) * max(1U, h >> 2) * 8;
        } else {
            bytes = max(1U, w >> 2) * max(1U, h >> 2) * 16;
        }
    } else {
        bytes = descriptor.dwFlags & DDSD_LINEARSIZE ? descriptor.dwLinearSize : 0;
    }
    for (unsigned int i = 0; i < levels; ++i) {
        D3DLOCKED_RECT rect;
        if (texture->LockRect(i, &rect, 0, 0) != D3D_OK) {
            return D3DERR_INVALIDCALL;
        }
        input.reader->Read(rect.pBits, bytes);
        texture->UnlockRect(i);
        bytes = max(1U, bytes >> 2);
    }
    if (width) {
        *width = w;
    }
    if (height) {
        *height = h;
    }
    *image = texture;
    return result;
}

static __forceinline bool ReadImage(CBitmapData& bitmap, const char* name, char* converted) {
    if (g_AssetMode.use_converted) {
        size_t length = std::strlen(name);
        strcpy_s(converted, MAX_PATH, name);
        std::memcpy(converted + length - 4, ".cv2", 4);
        return bitmap.LoadConverted(converted);
    }
    return bitmap.Load(name);
}

static HRESULT __stdcall LoadTexture(IDirect3DTexture9** image, const char* path,
                                     unsigned int* width, unsigned int* height) {
    HRESULT result = LoadDDS(image, path, width, height);
    if (result != D3DERR_INVALIDCALL) {
        return result;
    }

    // The fallback expects a game filename with a four-byte extension.
    CBitmapData bitmaps[3];
    char base[MAX_PATH];
    char name[MAX_PATH + 1];
    char converted[MAX_PATH];
    strcpy_s(base, MAX_PATH, path);
    base[std::strlen(path) - 4] = '\0';
    int levels = 1;
    if (g_Palette.colors) {
        int i = 0;
        do {
            bitmaps[i].palette = reinterpret_cast<unsigned short*>(g_Palette.colors);
        } while (++i < 3);
    }

    bitmaps[0].depth = 0;
    int level;
    for (level = g_BaseMip; level >= 0; --level) {
        if (level == 0) {
            strcpy_s(name, sizeof(name), path);
        } else {
            wsprintfA(name, "%s_%d.bmp", base, level);
        }
        if (ReadImage(bitmaps[0], name, converted)) {
            break;
        }
        if (level == 0) {
            return D3DERR_INVALIDCALL;
        }
    }
    // Only the requested base level can be extended with smaller mipmaps.
    bool full_chain = level == g_BaseMip;
    if (width) {
        *width = bitmaps[0].width;
    }
    if (height) {
        *height = bitmaps[0].height;
    }
    if (full_chain) {
        for (int i = 1; i < g_MipLevels && i < 3; ++i) {
            wsprintfA(name, "%s_%d.bmp", base, g_BaseMip + i);
            bitmaps[i].depth = 0;
            if (!ReadImage(bitmaps[i], name, converted)) {
                break;
            }
            ++levels;
        }
    }

    unsigned int h = bitmaps[0].height;
    unsigned int w = bitmaps[0].width;
    SquareOnly(w, h);
    if (bitmaps[0].depth == 32 || bitmaps[0].depth == 24) {
        result = CreateManagedTexture(h, w, levels, D3DFMT_A8R8G8B8, image);
    } else if (bitmaps[0].depth == 8 || bitmaps[0].depth == 16) {
        result = CreateManagedTexture(h, w, levels, D3DFMT_A1R5G5B5, image);
    }
    if (SUCCEEDED(result)) {
        for (int i = 0; i < levels; ++i) {
            __declspec(align(8)) D3DLOCKED_RECT rect;
            if ((*image)->LockRect(i, &rect, 0, 0) == D3D_OK) {
                if (bitmaps[i].depth == 8 && g_Palette.colors) {
                    bitmaps[i].palette = reinterpret_cast<unsigned short*>(g_Palette.colors);
                }
                CopyPixels(bitmaps[i], rect.pBits, bitmaps[i].depth, rect.Pitch);
                // Unlike DDS, the bitmap loader always unlocks level zero.
                (*image)->UnlockRect(0);
            }
        }
    }
    return result;
}

TextureHandle CTextureManager::Load(const char* path, unsigned int* width, unsigned int* height) {
    TextureHandle texture;
    if (FAILED(LoadTexture(Reserve(handles, texture), path, width, height))) {
        handles.Free(texture);
        return 0;
    }
    return texture;
}
