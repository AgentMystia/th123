#pragma once

#include "image_fixture.h"

// The resource opener is linked with the image loaders. Tests that read
// files directly should never upload a texture.
extern "C" HRESULT WINAPI D3DXCreateTexture(IDirect3DDevice9*, UINT, UINT, UINT, DWORD,
                                            D3DFORMAT, D3DPOOL, IDirect3DTexture9**) {
    assert(false);
    return E_NOTIMPL;
}
