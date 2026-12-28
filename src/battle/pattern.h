#pragma once

#include "battle/attack_object.h"

#include <deque>

extern std::deque<CharacterPatternData> g_CommonCharacterPatternData;

// Append trusted PAT records. Each action points into data, which must outlive
// all users of the map. A missing resource leaves each destination unchanged.
void LoadCharacterPatterns(const char* name, char palette,
                           std::map<int, CharacterPatternData*>* patterns,
                           std::deque<CharacterPatternData>* data,
                           std::vector<TextureHandle>* textures);
void LoadCommonPatterns();
void ReleaseCommonPatterns();
