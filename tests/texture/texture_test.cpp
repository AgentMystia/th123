// Inspect the level-zero request and the lifetime of its temporary surface.
#define CINTERFACE
#include "graphics/texture.h"
#include "core/pool_lock.h"
#include "../graphics/device_log.h"

#include <assert.h>
#include <stdexcept>

static IDirect3DTexture9 image;
static IDirect3DSurface9 surface;
static int queries;
static int releases;

static DWORD WINAPI TryLock(void* argument) {
    CCriticalSection* lock = static_cast<CCriticalSection*>(argument);
    if (!TryEnterCriticalSection(&lock->section)) {
        return 0;
    }
    lock->Leave();
    return 1;
}

// The caller already owns the device lock during surface queries. A different
// thread must be used because a critical section admits recursive acquisition.
static bool Available(CCriticalSection& lock) {
    HANDLE thread = CreateThread(0, 0, TryLock, &lock, 0, 0);
    assert(thread && WaitForSingleObject(thread, INFINITE) == WAIT_OBJECT_0);
    DWORD result;
    assert(GetExitCodeThread(thread, &result));
    CloseHandle(thread);
    return result != 0;
}

// Call the public guard entry points emitted by the texture object.
#pragma inline_depth(0)
static void CheckGuard(CCriticalSection& lock) {
    {
        NativeSectionGuard guard(lock);
        assert(!Available(lock));
    }
    assert(Available(lock));
    try {
        NativeSectionGuard guard(lock);
        assert(!Available(lock));
        throw 1;
    } catch (int) {
        assert(Available(lock));
    }
}
#pragma inline_depth()

static HRESULT WINAPI GetSurface(IDirect3DTexture9* texture, UINT level,
                                 IDirect3DSurface9** result) {
    assert(texture == &image && level == 0 && queries == releases);
    assert(!Available(g_GraphicsDevice.lock));
    *result = &surface;
    ++queries;
    return D3D_OK;
}

static HRESULT WINAPI GetDesc(IDirect3DSurface9* target, D3DSURFACE_DESC* desc) {
    assert(target == &surface && queries == releases + 1);
    desc->Width = 1536;
    desc->Height = 320;
    return D3D_OK;
}

static ULONG WINAPI ReleaseSurface(IDirect3DSurface9* target) {
    assert(target == &surface && queries == releases + 1);
    assert(!Available(g_GraphicsDevice.lock));
    ++releases;
    return 0;
}

int main() {
    IDirect3DSurface9Vtbl surface_api = {};
    surface_api.GetDesc = GetDesc;
    surface_api.Release = ReleaseSurface;
    surface.lpVtbl = &surface_api;
    IDirect3DTexture9Vtbl texture_api = {};
    texture_api.GetSurfaceLevel = GetSurface;
    image.lpVtbl = &texture_api;

    CTextureManager& textures = g_TextureManager;
    CheckGuard(textures.handles.lock);
    unsigned int width = 0, height = 0;
    textures.GetSize(0, &width, &height);
    assert(width == 256 && height == 256 && !queries);

    CHandleManager<IDirect3DTexture9*>& handles = textures.handles;
    TextureHandle id;
    id.parts.index = 1;
    id.parts.generation = 7;
    assert(!handles.Lookup(id));
    handles.generations.resize(2);
    handles.generations[1] = 6;
    assert(!handles.Lookup(id));

    // A valid generation with missing storage trips vector::at. The scope
    // guard must still release the handle pool's lock on this exceptional path.
    handles.generations[1] = 7;
    try {
        handles.Lookup(id);
        assert(false);
    } catch (const std::out_of_range&) {
        assert(Available(handles.lock));
    }

    handles.storage.push_back(&image);
    handles.entries.resize(2);
    handles.entries[1] = &handles.storage.back();
    assert(handles.Lookup(id) == handles.entries[1]);
    textures.bound[0] = id;
    textures.GetSize(id, &width, &height);
    assert(width == 1536 && height == 320 && queries == 1 && releases == 1);
    assert(Available(g_GraphicsDevice.lock) && Available(handles.lock));
    ++handles.generations[1];
    assert(!handles.Lookup(id));
    return 0;
}
