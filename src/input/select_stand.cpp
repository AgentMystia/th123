#include "framework/scenes.h"
#include "framework/asset_mode.h"
#include "core/character_name.h"
#include "texture/palette.h"
#include <windows.h>

static bool BeginStandChange(CSelect& scene, int player, int character) {
    if (character == CSelect::kRandom) {
        return false;
    }
    scene.unknown_22c4[player] = false;
    return true;
}

void CSelect::RefreshStand(int player, int character, int palette, bool restart) {
    EffectObjectBase*& stand = stands[player];
    if (!BeginStandChange(*this, player, character)) {
        return;
    }

    // A palette swap preserves the pose. Selecting a new character restarts it.
    int frame = 0;
    int time = 0;
    char path[MAX_PATH];
    if (stand && !restart) {
        frame = stand->frame;
        time = stand->frame_time;
    } else if (restart) {
        g_TextureManager.Release(circle_textures[player]);
        unsigned int width, height;
        wsprintfA(path, "data/scene/select/character/08b_circle/circle_%02d.bmp", character);
        circle_textures[player] = g_TextureManager.Load(path, &width, &height);
        circles[player].SetTexture(circle_textures[player], 0, 0, width, height,
                                   width / 2, height / 2);
    }
    effects[player].Clear();
    wsprintfA(path, "data/character/%s/palette%03d.bmp", CharacterName(character), palette);
    g_AssetMode.LoadPalette(path, &g_Palette, 16);
    wsprintfA(path, "data/scene/select/character/%s/stand.pat", CharacterName(character));
    effects[player].Load(path, 0);
    stand = effects[player].Create(0, stand_anchors[player]->position.x,
                                   stand_anchors[player]->position.y, 1, 0, NULL);
    stand->SetFrame(static_cast<short>(frame));
    stand->frame_time = static_cast<short>(time);
}
