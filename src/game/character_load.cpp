#include "battle/character.h"
#include "battle/pattern.h"
#include "core/character_name.h"

void Character::LoadResources() {
    LoadCharacterPatterns(CharacterName(character_id), palette, patterns, &pattern_data, textures);
    LoadSounds();
    deck.Load(character_id, control_mode == kStoryOpponent, false);

    const char* name = CharacterName(character_id);
    char path[MAX_PATH];
    wsprintfA(path, "data/character/%s/face/face%03d.bmp", name, 0);
    unsigned int width, height;
    portrait_texture = g_TextureManager.Load(path, &width, &height);
    portrait.SetTexture(portrait_texture, 0, 0, width, height);
    if (player_index == 1)
        portrait.SetScale(-1.0f, 1.0f);

    for (int i = 0; i < 10; ++i) {
        wsprintfA(path, "data/character/%s/back/spell%03d.bmp", name, i);
        TextureHandle background = g_TextureManager.Load(path, 0, 0);
        if (!background)
            break;
        auxiliary_textures.push_back(background);
    }
    cut_in.Load(character_id, player_index);
}
