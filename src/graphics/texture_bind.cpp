#include "graphics/texture_binding.h"

void CTextureManager::Bind(TextureHandle texture, unsigned int stage) {
    BindTexture(*this, texture.value, stage);
}
