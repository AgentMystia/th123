#pragma once

#include "core/handle_manager.h"

struct IDirect3DTexture9;
class CFont;

// A handle contains a slot and a generation, each 16 bits. Zero unbinds a stage.
struct TextureHandle : ResourceHandle {
    TextureHandle(unsigned int value = 0) : ResourceHandle(value) {}
};

TH123_SIZE(TextureHandle, 4);

class CTextureManager {
public:
    enum { kStageCount = 8 };

    TextureHandle Load(const char* path, unsigned int* width, unsigned int* height);
    TextureHandle CreateText(const char* text, CFont* font, unsigned int width,
                             unsigned int height, int* text_width, int* text_height);
    // Release requires a live handle. Zero is a no-op and returns false.
    bool Release(TextureHandle texture);
    void Bind(TextureHandle texture, unsigned int stage = 0);
    void GetSize(TextureHandle texture, unsigned int* width, unsigned int* height);

    CHandleManager<IDirect3DTexture9*> handles;
    TextureHandle bound[kStageCount];

private:
    class Upload;
};

TH123_OFFSET(CTextureManager, bound, 0x64);

extern CTextureManager g_TextureManager;

// Bitmap fallback starts at g_BaseMip and requests up to g_MipLevels levels.
extern int g_MipLevels;
extern int g_BaseMip;
