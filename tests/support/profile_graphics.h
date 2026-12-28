#pragma once

#include "../graphics/test_device.h"
#include "graphics/renderer.h"

#include <assert.h>

// Each file test is a single translation unit. Link the real profile and
// sprite constructors, and fail if testing the file format touches the GPU.
CRenderer g_Renderer;
CTextureManager g_TextureManager;

// The file tests should never need to touch a texture cache.
bool CTextureManager::Release(TextureHandle) {
    assert(false);
    return false;
}

template<>
IDirect3DTexture9** CHandleManager<IDirect3DTexture9*>::Lookup(ResourceHandle) {
    assert(false);
    return 0;
}

void CTextureManager::Bind(TextureHandle, unsigned int) {
    assert(false);
}

void CTextureManager::GetSize(TextureHandle, unsigned int*, unsigned int*) {
    assert(false);
}
