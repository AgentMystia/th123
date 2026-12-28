#include "battle/pattern.h"

#include "battle/character.h"

void LoadCommonPatterns() {
    LoadCharacterPatterns("common", 0, &g_CommonCharacterPatterns, &g_CommonCharacterPatternData,
                          &g_CommonCharacterTextures);
}

void ReleaseCommonPatterns() {
    for (size_t i = 0; i < g_CommonCharacterTextures.size(); ++i) {
        g_TextureManager.Release(g_CommonCharacterTextures[i]);
    }
    g_CommonCharacterTextures.clear();
    g_CommonCharacterPatternData.clear();
    g_CommonCharacterPatterns.clear();
}
