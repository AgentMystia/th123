#include "battle/character.h"
#include "battle/pattern.h"

std::deque<CharacterPatternData> g_CommonCharacterPatternData;
std::map<int, CharacterPatternData*> g_CommonCharacterPatterns;
std::vector<TextureHandle> g_CommonCharacterTextures;
