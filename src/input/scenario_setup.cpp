#include "framework/scenes.h"
#include "game/match.h"
#include "game/mode.h"
#include "graphics/design_elements.h"
#include "input/profile.h"
#include "input/progress.h"
#include <stdio.h>

CSelectScenario::CSelectScenario() {
    unsigned int w, h;
    background_texture = g_TextureManager.Load("data/scene/select/bg.bmp", &w, &h);
    background.SetTexture(background_texture, 0, 0, w, h);
    clear_texture = g_TextureManager.Load("data/scene/select/scenario/star.bmp", &w, &h);
    clear_mark.SetTexture(clear_texture, 0, 0, w, h);
    option_textures[0] = g_TextureManager.Load("data/scene/select/scenario/2_list_seat.bmp", &w, &h);
    options[0].SetTexture(option_textures[0], 0, 0, w, h);
    option_textures[1] = g_TextureManager.Load("data/scene/select/scenario/2_moji.bmp", &w, &h);
    options[1].SetTexture(option_textures[1], 0, 0, w, h);
    difficulty_textures[0] = g_TextureManager.Load("data/scene/select/scenario/easy.bmp", &w, &h);
    difficulties[0].SetTexture(difficulty_textures[0], 0, 0, w, h, 19, 0);
    difficulty_textures[1] = g_TextureManager.Load("data/scene/select/scenario/normal.bmp", &w, &h);
    difficulties[1].SetTexture(difficulty_textures[1], 0, 0, w, h, 24, 0);
    difficulty_textures[2] = g_TextureManager.Load("data/scene/select/scenario/hard.bmp", &w, &h);
    difficulties[2].SetTexture(difficulty_textures[2], 0, 0, w, h, 19, 0);
    difficulty_textures[3] = g_TextureManager.Load("data/scene/select/scenario/lunatic.bmp", &w, &h);
    difficulties[3].SetTexture(difficulty_textures[3], 0, 0, w, h, 27, 0);
    deck_texture = g_TextureManager.Load("data/scene/select/character/kidoairaku.bmp", &w, &h);
    deck_icons.SetTexture(deck_texture, 0, 0, 32, 32);
    profile_name = &Profile(0)->name_sprite;
    characters.clear();
    if (GameMode() == kStoryMode) {
        characters.push_back(kSanae);
        if (GetGameProgress()->story_enabled[kChirno]) {
            characters.push_back(kChirno);
        }
        if (GetGameProgress()->story_enabled[kMeirin]) {
            characters.push_back(kMeirin);
        }
    } else if (GameMode() == kArcadeMode) {
        for (int i = 0; i < kPlayableCharacters; ++i) {
            if (GetGameProgress()->seen[i]) {
                characters.push_back(static_cast<CharacterId>(i));
            }
        }
    }
    count = characters.size();
    char path[MAX_PATH];
    for (int i = 0; i < count; ++i) {
        sprintf_s(path, sizeof(path), "data/scene/select/character/01b_name/name_%02d.bmp", characters[i]);
        name_textures[characters[i]] = g_TextureManager.Load(path, &w, &h);
        names[characters[i]].SetTexture(name_textures[characters[i]], 0, 0, w, h);
    }
    design.Load("data/scene/select/scenario/sc.dat");
    design.Find(name_anchor, 200);
    design.Find(mode_label, GameMode() == kArcadeMode ? 401 : 400);
    design.Find(profile_anchor, 300);
    profile_anchor->visible = true;
    mode_label->visible = true;
    for (int i = 0; i < 3; ++i) {
        design.Find(labels[i], 500 + i);
    }
    labels[0]->visible = true;
    slide_offset = slide_start = 0.0f;
    slide_frames = 0;
    guides[0].Load(92);
    guides[1].Load(93);
}

CSelectScenario::~CSelectScenario() {
    g_TextureManager.Release(difficulty_textures[0]);
    g_TextureManager.Release(difficulty_textures[1]);
    g_TextureManager.Release(difficulty_textures[2]);
    g_TextureManager.Release(difficulty_textures[3]);
    g_TextureManager.Release(deck_texture);
    g_TextureManager.Release(option_textures[0]);
    g_TextureManager.Release(option_textures[1]);
    g_TextureManager.Release(portrait_texture);
    g_TextureManager.Release(clear_texture);
    g_TextureManager.Release(background_texture);
    for (int i = 0; i < count; ++i) {
        g_TextureManager.Release(name_textures[characters[i]]);
    }
    design.Clear();
}
