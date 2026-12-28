#include "framework/scenes.h"
#include "framework/asset_mode.h"
#include "core/character_name.h"
#include "texture/palette.h"
#include <windows.h>

void CSelect::RefreshStand(int player, int character, int palette, bool restart) {
    if (character == kRandom) {
        return;
    }
    unknown_22c4[player] = false;
    // A palette swap preserves the pose. Selecting a new character restarts it.
    int frame = 0;
    int time = 0;
    char path[MAX_PATH];
    if (stands[player] && !restart) {
        frame = stands[player]->frame;
        time = stands[player]->frame_time;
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
    stands[player] = effects[player].Create(0, stand_anchors[player]->position.x,
                                          stand_anchors[player]->position.y, 1, 0, NULL);
    stands[player]->SetFrame(static_cast<short>(frame));
    stands[player]->frame_time = static_cast<short>(time);
}
