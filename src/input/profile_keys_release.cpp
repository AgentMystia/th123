#include "input/profile_keys.h"

CProfileKeyConfig::~CProfileKeyConfig() {
    g_TextureManager.Release(key_texture);
    g_TextureManager.Release(pad_texture);
    design.Clear();
}
