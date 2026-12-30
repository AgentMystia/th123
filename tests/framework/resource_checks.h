#pragma once

#include "../graphics/effect_api.h"
#include "../image/design_index_checks.h"
#include "../image/png_fixture.h"
#include "../sound/stream_fixture.h"
#include "core/sound.h"
#include "io/package_file.h"

#include <assert.h>

// Keep the startup object and real resource managers. No game assets are used
// and the application test should never request a hardware texture.
int g_MipLevels;
int g_BaseMip;
unsigned int g_PackageCount;
ResourceHandle g_SystemSounds[128];

HANDLE __stdcall OpenPackageFile(const char*, DWORD*, DWORD*) throw() {
    assert(false);
    return 0;
}

bool CPackageFileReader::Read(void*, DWORD) {
    assert(false);
    return false;
}

extern "C" HRESULT WINAPI D3DXCreateTexture(IDirect3DDevice9*, UINT, UINT, UINT, DWORD,
                                            D3DFORMAT, D3DPOOL, IDirect3DTexture9**) {
    assert(false);
    return E_NOTIMPL;
}

HRESULT WINAPI D3DXCreateEffect(IDirect3DDevice9*, const void*, UINT, const D3DXMACRO*,
                                ID3DXInclude*, DWORD, ID3DXEffectPool*, ID3DXEffect**,
                                ID3DXBuffer**) {
    assert(false);
    return E_NOTIMPL;
}

static void CheckResources() {
    // Exercise both tree rotations, a duplicate key and the visible zero ID.
    design_fixture::CheckIndex("layout.dat");

    // The first missing bitmap grows the texture-slot vector. The second
    // lookup reuses that slot with a different generation.
    CHandleManager<IDirect3DTexture9*>& handles = g_TextureManager.handles;
    for (unsigned i = 1; i <= 2; ++i) {
        assert(!g_TextureManager.Load("missing.bmp", 0, 0));
        assert(handles.generation == i && handles.entries.size() == 1);
        assert(handles.free_slots.size() == 1 && handles.free_slots.front() == 0);
    }
}
