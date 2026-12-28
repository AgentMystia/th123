#include "framework/scenes.h"
#include "game/match.h"
#include "game/mode.h"
#include "game/network_display.h"
#include "graphics/design_elements.h"
#include "graphics/design_lookup.h"
#include "input/profile.h"
#include "input/progress.h"
#include "input/select_roster.h"
#include "io/game_config.h"

static inline void UseStandaloneRoster(int& characters, int& stages,
                                       const CharacterId*& roster, const int*& stage_ids,
                                       const int*& track_ids, const int*& alternate_ids) {
    characters = SelectRoster::kStandaloneCount;
    stages = SelectRoster::kStandaloneCount;
    roster = g_SelectRoster.standalone_characters;
    stage_ids = g_SelectRoster.standalone_stages;
    track_ids = g_SelectRoster.standalone_tracks;
    alternate_ids = g_SelectRoster.standalone_alternates;
}

CSelect::CSelect() {
    unsigned int width, height;
    background_texture = g_TextureManager.Load("data/scene/select/bg.bmp", &width, &height);
    background.SetTexture(background_texture, 0, 0, width, height);
    deck_texture = g_TextureManager.Load("data/scene/select/character/kidoairaku.bmp",
                                          &width, &height);
    deck_icons.SetTexture(deck_texture, 0, 0, 32, 32);
    character_design.Load("data/scene/select/character/character.dat");

    int characters_available = SelectRoster::kFullCount;
    int stages_available = SelectRoster::kFullCount;
    const CharacterId* roster = g_SelectRoster.full_characters;
    const int* stage_ids = g_SelectRoster.full_stages;
    const int* track_ids = g_SelectRoster.full_tracks;
    const int* alternate_ids = g_SelectRoster.full_alternates;
    CNetworkBase* display = CurrentNetwork();
    if (display) {
        profile_names[0] = &display->name_sprites[0];
        profile_names[1] = &display->name_sprites[1];
        if (display->standalone) {
            UseStandaloneRoster(characters_available, stages_available, roster, stage_ids,
                                track_ids, alternate_ids);
        }
    } else {
        profile_names[0] = &Profile(0)->name_sprite;
        profile_names[1] = &Profile(1)->name_sprite;
        if (IsStandalone()) {
            UseStandaloneRoster(characters_available, stages_available, roster, stage_ids,
                                track_ids, alternate_ids);
        }
    }
    character_design.Find(icon_anchor, 500);
    icon_anchor->visible = true;
    for (int i = 0; i < 2; ++i) {
        character_design.Find(name_anchors[i], 100 + i);
        character_design.Find(portrait_anchors[i], 900 + i);
        character_design.Find(circle_anchors[i], 800 + i);
        character_design.Find(stand_anchors[i], 700 + i);
        character_design.Find(deck_anchors[i], 720 + i);
        character_design.Find(profile_anchors[i], 300 + i);
        character_design.Find(wheel_anchors[i], 600 + i);
        character_design.Find(selection_markers[i], 400 + i);
        character_design.Find(strips[i], 1000 + i);
        character_design.Find(profile_frames[i], 710 + i);
        character_design.Find(deck_horizontal[i], 320 + i);
        character_design.Find(deck_vertical[i], 310 + i);
        strips[i]->visible = true;
        profile_frames[i]->visible = true;
        deck_horizontal[i]->visible = true;
        deck_vertical[i]->visible = true;
        selection_markers[i]->visible = true;
        stands[i] = NULL;
    }
    character_design.Find(title, 11);
    title->visible = true;

    for (int i = 0; i < stages_available; ++i) {
        if (i > 0 && !display && !GetGameProgress()->HasStage(stage_ids[i])) {
            continue;
        }
        stages.push_back(stage_ids[i]);
        tracks.push_back(track_ids[i]);
        if (alternate_ids[i] == 34 && !display) {
            if (GetGameProgress()->cleared_difficulties) {
                alternate_tracks.push_back(alternate_ids[i]);
            } else {
                alternate_tracks.push_back(-1);
            }
        } else {
            alternate_tracks.push_back(alternate_ids[i]);
        }
        track_slots.push_back(i);
    }
    // Alternates occupy additional rows after the stage defaults. The original
    // indexes the edition table with the filtered list index on this pass.
    for (unsigned int i = 0; i < alternate_tracks.size(); ++i) {
        if (alternate_tracks[i] >= 0) {
            tracks.push_back(alternate_ids[i]);
            track_slots.push_back(tracks[i] + stages_available);
        }
    }
    stage_count = stages.size();
    track_count = tracks.size();
    char path[MAX_PATH];
    for (int i = 0; i < characters_available; ++i) {
        CharacterId id = roster[i];
        if (display || id == kPlayableCharacters || GetGameProgress()->seen[id]) {
            characters.push_back(id);
            wsprintfA(path, "data/scene/select/character/01b_name/name_%02d.bmp", id);
            name_textures[id] = g_TextureManager.Load(path, &width, &height);
            names[id].SetTexture(name_textures[id], 0, 0, width, height);
        }
    }
    character_count = characters.size() - 1;
    for (int i = 0; i < character_count; ++i) {
        wsprintfA(path, "data/scene/select/character/05a_selcha/selcha_%02d.bmp", characters[i]);
        icon_textures[i] = g_TextureManager.Load(path, &width, &height);
        icons[i].SetTexture(icon_textures[i], 0, 0, width, height);
    }
    for (int i = 0; i < 2; ++i) {
        wsprintfA(path, "data/scene/select/character/06b_wheel%dp.bmp", i + 1);
        wheel_textures[i] = g_TextureManager.Load(path, &width, &height);
        wheels[i].SetTexture(wheel_textures[i], 0, 0, width, height, width / 2, height / 2);
        circle_angles[i] = 0;
        slide_frames[i] = 0;
        portrait_frames[i] = 0;
        stand_frames[i] = 0;
        deck_frames[i] = 0;
        roulette_frames[i] = 0;
    }
    g_TextureManager.GetSize(icon_textures[0], &width, &height);
    icon_spacing = static_cast<float>(width);
    icon_offset = static_cast<float>((640.0 - icon_spacing * character_count) * 0.5);
    FindElement(character_design, panel_anchor, 400);
    panel_textures[0] = g_TextureManager.Load("data/scene/select/character/back1.bmp",
                                               &width, &height);
    panel_textures[1] = g_TextureManager.Load("data/scene/select/character/back2.bmp",
                                               &width, &height);
    background_design.Load("data/menu/menuBack.dat");
    background_design.SetColor(0);

    stage_design.Load("data/scene/select/bg/bg.dat");
    for (int i = 0; i < stage_count; ++i) {
        wsprintfA(path, "data/scene/select/bg/bg_pict%02d.bmp", stages[i]);
        preview_textures[i] = g_TextureManager.Load(path, &width, &height);
        previews[i].SetTexture(preview_textures[i], 0, 0, width, height);
        wsprintfA(path, "data/scene/select/bg/bg_name%02d.bmp", stages[i]);
        stage_textures[i] = g_TextureManager.Load(path, &width, &height);
        stage_names[i].SetTexture(stage_textures[i], 0, 0, width, height);
    }
    for (int i = 0; i < track_count; ++i) {
        wsprintfA(path, "data/infoeffect/st%02d.bmp", tracks[i]);
        track_textures[i] = g_TextureManager.Load(path, &width, &height);
        track_names[i].SetTexture(track_textures[i], 0, 0, width, height, width, 0);
    }
    FindElement(stage_design, preview_anchor, 100);
    FindElement(stage_design, stage_anchor, 200);
    FindElement(stage_design, track_anchor, 300);
    for (int i = 0; i < 3; ++i) {
        stage_design.Find(labels[i], 500 + i);
    }
    labels[0]->visible = true;
    labels[1]->visible = true;
    slide_offset = slide_start = 0.0f;
    stage_slide_frames = 0;
    opacity = 0;
    frame = 0;
    intro_frames = 15;
    if (GameMode() == kHostMode || GameMode() == kClientMode) {
        guides[0].Load(3);
        guides[1].Load(4);
    } else {
        guides[0].Load(90);
        guides[1].Load(91);
    }
}

CSelect::~CSelect() {
    effects[0].Clear();
    effects[1].Clear();
    g_TextureManager.Release(panel_textures[0]);
    g_TextureManager.Release(panel_textures[1]);
    g_TextureManager.Release(deck_texture);
    g_TextureManager.Release(portrait_textures[0]);
    g_TextureManager.Release(portrait_textures[1]);
    g_TextureManager.Release(circle_textures[0]);
    g_TextureManager.Release(circle_textures[1]);
    g_TextureManager.Release(wheel_textures[0]);
    g_TextureManager.Release(wheel_textures[1]);
    g_TextureManager.Release(unknown_20d0);
    for (int i = 0; i < kPortraitSlots; ++i) {
        g_TextureManager.Release(name_textures[i]);
    }
    for (int i = 0; i < kPlayableCharacters; ++i) {
        g_TextureManager.Release(icon_textures[i]);
    }
    g_TextureManager.Release(background_texture);
    character_design.Clear();
    stage_design.Clear();
    background_design.Clear();
    for (int i = 0; i < stage_count; ++i) {
        g_TextureManager.Release(preview_textures[i]);
        g_TextureManager.Release(stage_textures[i]);
    }
    for (int i = 0; i < track_count; ++i) {
        g_TextureManager.Release(track_textures[i]);
    }
}
