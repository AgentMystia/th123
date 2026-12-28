#include "graphics/texture.h"
#include "graphics/texture_binding.h"
#include "core/handle_free.h"

bool CTextureManager::Release(TextureHandle texture) {
    if (!texture) {
        return false;
    }
    for (int stage = 0; stage < kStageCount; ++stage) {
        if (bound[stage] == texture) {
            BindTexture(*this, 0, stage);
        }
    }
    IDirect3DTexture9** entry = handles.Lookup(texture);
    if (*entry) {
        (*entry)->Release();
        *entry = 0;
    }
    handles.Free(texture);
    return true;
}
