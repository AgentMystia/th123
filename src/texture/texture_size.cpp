#include "graphics/texture.h"
#include "graphics/device.h"
#include "core/handle_manager_impl.h"

void CTextureManager::GetSize(TextureHandle texture, unsigned int* width, unsigned int* height) {
    // A null handle denotes a 256x256 placeholder in the sprite layout.
    if (!texture) {
        *width = 256;
        *height = 256;
        return;
    }

    // Query the level-zero surface under the device lock, even when already bound.
    EnterCriticalSection(&g_GraphicsDevice.lock.section);
    IDirect3DSurface9* surface;
    __declspec(align(8)) D3DSURFACE_DESC desc;
    (*handles.Lookup(texture))->GetSurfaceLevel(0, &surface);
    surface->GetDesc(&desc);
    *width = desc.Width;
    *height = desc.Height;
    surface->Release();
    LeaveCriticalSection(&g_GraphicsDevice.lock.section);
}
