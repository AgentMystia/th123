#include "framework/scenes.h"
#include "battle/match_setup.h"
#include "core/random.h"
#include "graphics/renderer.h"
#include "game/scene_menus.h"
#include <windows.h>

void CSelect::RefreshPortrait(int player, int character) {
    slide_frames[player] = 15;
    if (character != kRandom) {
        g_TextureManager.Release(portrait_textures[player]);
        char path[MAX_PATH];
        unsigned int width, height;
        wsprintfA(path, "data/scene/select/character/09b_character/character_%02d.bmp", character);
        portrait_textures[player] = g_TextureManager.Load(path, &width, &height);
        portraits[player].SetTexture(portrait_textures[player], 0, 0, width, height);
        portrait_frames[player] = 15;
    }
}

bool CSelect::Draw() {
    if (!g_Renderer.BeginScene()) {
        return false;
    }
    g_Renderer.SetFilterMode(kFilterLinear);
    DrawCharacters();
    DrawStages();
    g_Renderer.SetFilterMode(kFilterPoint);
    guides[0].Draw();
    guides[1].Draw();
    g_Renderer.EndScene();
    return true;
}

void CSelect::ResolveRandomChoices() {
    for (int i = 0; i < 2; ++i) {
        if (setup->players[i].character == kRandom) {
            setup->players[i].character = characters[RandomRange(character_count)];
            setup->players[i].deck_slot = static_cast<signed char>(RandomRange(kDeckSlots));
            setup->players[i].palette = 0;
            setup->random_character[i] = true;
            setup->random_deck[i] = true;
        } else {
            setup->random_character[i] = false;
            setup->random_deck[i] = random_deck[i];
        }
    }
    // Only a random first player yields to a manually chosen second player.
    if (setup->players[0].character == setup->players[1].character &&
        setup->players[0].palette == setup->players[1].palette) {
        if (setup->random_character[0] && !setup->random_character[1]) {
            setup->players[0].palette = 1;
        } else {
            setup->players[1].palette = 1;
        }
    }

    if (stage_cursor.index) {
        setup->stage = static_cast<signed char>(stages[stage_cursor.index]);
        setup->random_stage = false;
        if (track_cursor.index) {
            setup->music = static_cast<signed char>(tracks[track_cursor.index]);
            setup->random_track = false;
        } else {
            int index = RandomRange(track_count - 1) + 1;
            setup->music = static_cast<signed char>(tracks[index]);
            setup->random_track = true;
        }
    } else {
        int index = RandomRange(stage_count - 1) + 1;
        setup->stage = static_cast<signed char>(stages[index]);
        if (track_cursor.index) {
            setup->music = static_cast<signed char>(tracks[track_cursor.index]);
            setup->random_track = false;
        } else {
            // Two random selections use the chosen stage's own tracks.
            setup->music = static_cast<signed char>(tracks[index]);
            if (alternate_tracks[index] >= 0 && RandomRange(2)) {
                setup->music = static_cast<signed char>(alternate_tracks[index]);
            }
            setup->random_track = true;
        }
        setup->random_stage = true;
    }
}

void CSelect::Leave(int) {
    CloseSceneMenus();
}
