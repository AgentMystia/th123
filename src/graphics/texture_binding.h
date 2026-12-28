#pragma once

#include "graphics/device.h"
#include "graphics/texture.h"

static __forceinline void BindTexture(CTextureManager& manager, TextureHandle texture,
                                       unsigned int stage) {
    if (!texture) {
        g_GraphicsDevice.device->SetTexture(stage, 0);
        manager.bound[stage] = texture;
    } else if (texture != manager.bound[stage]) {
        g_GraphicsDevice.device->SetTexture(stage, *manager.handles.Lookup(texture));
        manager.bound[stage] = texture;
    }
}
