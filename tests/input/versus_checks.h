#pragma once

#include "core/random.h"
#include "input/select_roster.h"
#include "stand_fixture.h"

static void PrepareSelection(int mode) {
    g_GameMode = mode;
    g_MenuController->Clear();
    g_PlayerInputs[0] = g_MenuController;
    g_PlayerInputs[1] = NULL;
    g_PlayerDevices[0] = kKeyboardDevice;
    g_PlayerDevices[1] = kNoDevice;
    g_RequestedMenu = kNoMenu;
    SetReplayMode(0);
    MatchSetup& setup = g_MatchSetup;
    for (int i = 0; i < 2; ++i) {
        setup.players[i].character = kReimu;
        setup.players[i].palette = 0;
        setup.players[i].deck_slot = 2;
        setup.random_character[i] = false;
        setup.random_deck[i] = false;
    }
    setup.stage = 10;
    setup.music = 40;
    setup.random_stage = setup.random_track = false;
}

static void EnterSelection(CSelect& scene) {
    int requests = select_tracks;
    scene.Enter(kSceneTitle);
    assert(select_tracks == requests + 1);
    assert(scene.state == CSelect::kCharacters && scene.allow_join);
    assert(!scene.ready[0] && !scene.ready[1] && !scene.stands[0] && !scene.stands[1]);
    assert(scene.selection_markers[0]->offset.x == 3200 &&
           scene.selection_markers[1]->offset.x == -2560);
    // The synthetic layout supplies the panel texture dimensions used by SetUV.
    for (int i = 0; i < 2; ++i) {
        scene.panels[i].SetTexture(scene.panel_textures[i], 0, 0, 64, 16);
    }
}

static void DrawSelection(CSelect& scene) {
    AttachDevice();
    int ends = g_Log.ends;
    g_Log.draw_count = 0;
    g_Log.begin_result = E_FAIL;
    assert(!scene.Draw() && !g_Log.draw_count && g_Log.ends == ends);
    g_Log.begin_result = D3D_OK;
    memset(deck_columns, 0, sizeof(deck_columns));
    drawing_versus = &scene;
    assert(scene.Draw() && g_Log.ends == ends + 1);
    drawing_versus = NULL;
    assert(DrawsForTexture(scene.wheel_textures[0]) == 2);
    assert(DrawsForTexture(scene.wheel_textures[1]) == 2);
    for (int i = 0; i < scene.character_count; ++i) {
        assert(DrawsForTexture(scene.icon_textures[i]) == 1);
    }
}

static void TestVersusCpu() {
    PrepareSelection(kVersusCpuMode);
    GameProgress& progress = *GetGameProgress();
    progress.stages.clear();
    assert(!progress.HasStage(10));
    for (int i = 1; i < SelectRoster::kStandaloneCount; ++i) {
        progress.UnlockStage(g_SelectRoster.standalone_stages[i]);
    }
    progress.cleared_difficulties = 0;
    for (int i = 0; i < kPlayableCharacters; ++i) {
        progress.seen[i] = i == kReimu || i == kSanae || i == kChirno;
    }
    CSelect scene;
    assert(scene.character_count == 3 && scene.characters[0] == kReimu);
    assert(scene.characters[1] == kSanae && scene.characters[2] == kChirno);
    assert(scene.characters.back() == kPlayableCharacters);
    assert(scene.stage_count == 10 && scene.track_count == 10 && scene.alternate_tracks[6] == -1);
    assert(scene.icon_spacing == 32 && scene.icon_offset == 272);
    EnterSelection(scene);
    assert(scene.stage_cursor.index == 1 && scene.track_cursor.index == 1);
    assert(scene.profile_anchors[0]->visible && !scene.profile_anchors[1]->visible);
    assert(scene.Update() == kSceneSelect);
    assert(scene.inputs[0] == g_MenuController && !scene.inputs[1]);
    assert(scene.frame == 1 && scene.intro_frames == 14 && scene.opacity == -15);
    assert(scene.strips[0]->offset.x == 639.5f && scene.strips[1]->offset.x == 0.5f);
    assert(scene.panels[0].vertices[0].v == -scene.panels[1].vertices[0].v);

    InputCounters& held = g_MenuController->held;
    TextureHandle portrait = scene.portrait_textures[0];
    held.horizontal = -1;
    assert(scene.Update() == kSceneSelect && g_MatchSetup.players[0].character == kChirno);
    assert(!textures[portrait].live && scene.slide_frames[0] == 15);
    held.horizontal = 1;
    assert(scene.Update() == kSceneSelect && g_MatchSetup.players[0].character == kReimu);
    g_MenuController->Clear();
    held.buttons[0] = 1;
    assert(scene.Update() == kSceneSelect && scene.ready[0] == CSelect::kChoosingDeck);
    assert(scene.stands[0]->action == 0 && !scene.stands[1]);
    assert(!strcmp(last_palette, "data/character/test/palette000.bmp"));
    assert(palette_loads == 1 && pattern_loads == 1);
    TextureHandle circle = scene.circle_textures[0];
    TextureHandle stand = scene.effects[0].textures.front();
    g_MenuController->Clear();
    for (int i = 0; i < 4; ++i) {
        assert(scene.Update() == kSceneSelect);
    }
    assert(scene.stands[0]->frame == 1 && !scene.stands[0]->frame_time);
    held.vertical = 1;
    assert(scene.Update() == kSceneSelect && g_MatchSetup.players[0].palette == 1);
    assert(scene.stands[0]->frame == 1 && scene.stands[0]->frame_time == 1);
    assert(scene.circle_textures[0] == circle && !textures[stand].live);
    assert(!strcmp(last_palette, "data/character/test/palette001.bmp"));
    DrawSelection(scene);
    assert(deck_columns[2] == 1 && DrawsForTexture(circle) == 1);
    assert(DrawsForTexture(scene.effects[0].textures.front()) == 1);

    // The same controller selects the second character after the first locks in.
    g_MenuController->Clear();
    held.buttons[0] = 1;
    assert(scene.Update() == kSceneSelect && scene.ready[0] == CSelect::kReady);
    assert(scene.stands[0]->action == 1 && !scene.inputs[1]);
    assert(scene.Update() == kSceneSelect && scene.ready[1] == CSelect::kChoosingDeck);
    assert(scene.inputs[1] == g_MenuController && scene.stands[1]->action == 0);
    g_MenuController->Clear();
    held.vertical = 1;
    assert(scene.Update() == kSceneSelect && g_MatchSetup.players[1].palette == 2);
    assert(scene.options[1].vertical.index == 2);
    g_MenuController->Clear();
    held.horizontal = 1;
    assert(scene.Update() == kSceneSelect && scene.options[1].horizontal.index == 3);
    assert(scene.Update() == kSceneSelect && scene.options[1].horizontal.index == 4);
    g_MenuController->Clear();
    held.buttons[0] = 1;
    assert(scene.Update() == kSceneSelect && scene.ready[1] == CSelect::kChoosingDirection);
    g_MenuController->Clear();
    for (int i = 0; i < 15; ++i) {
        assert(scene.Update() == kSceneSelect);
    }
    assert(scene.roulette_frames[1] == 15 && scene.stands[0]->action == 2);
    DrawSelection(scene);
    assert(deck_columns[0] == 1 && deck_columns[1] == 1);
    assert(deck_columns[2] == 2 && deck_columns[3] == 1 && !deck_columns[4]);
    held.vertical = -1;
    assert(scene.Update() == kSceneSelect && g_MatchSetup.players[1].deck_slot == 0);
    held.horizontal = 1;
    assert(scene.Update() == kSceneSelect && g_MatchSetup.players[1].deck_slot == 3);
    g_MenuController->Clear();
    held.buttons[0] = 1;
    assert(scene.Update() == kSceneSelect && scene.state == CSelect::kStages);
    assert(scene.opacity == -900 && scene.random_deck[1]);
    // Confirmation is gated for sixty frames. On the first eligible frame
    // changing stage takes precedence and also changes the track selection.
    for (int i = 0; i < 59; ++i) {
        assert(scene.Update() == kSceneSelect && !versus_starts);
    }
    assert(scene.opacity == -15);
    held.vertical = 1;
    assert(scene.Update() == kSceneSelect && !scene.opacity && scene.stage_slide_frames == 10);
    assert(scene.stage_cursor.index == 2 && scene.track_cursor.index == 2);
    g_MenuController->Clear();
    for (int i = 0; i < 17; ++i) {
        assert(scene.Update() == kSceneSelect);
    }
    assert(scene.opacity == 255 && scene.slide_offset == 0 && !scene.stage_slide_frames);
    assert(!scene.guides[0].visible && scene.guides[1].visible);
    held.horizontal = 1;
    assert(scene.Update() == kSceneSelect && scene.track_cursor.index == 3);
    DrawSelection(scene);
    assert(DrawsForTexture(scene.preview_textures[2]) == 1);
    assert(DrawsForTexture(scene.track_textures[2]) == 0 &&
           DrawsForTexture(scene.track_textures[3]) == 2);
    assert(scene.previews[2].vertices[0].color == 0xffffffff);
    int fades = title_fades;
    g_MenuController->Clear();
    held.buttons[0] = 1;
    assert(scene.Update() == kSceneLoading && versus_starts == 1 && title_fades == fades + 1);
    assert(g_MatchSetup.stage == 11 && g_MatchSetup.music == 42 && last_cue == 61);
    assert(!g_MatchSetup.random_stage && !g_MatchSetup.random_track);
    assert(!g_MatchSetup.random_deck[0] && g_MatchSetup.random_deck[1]);
    scene.Leave(kSceneLoading);
    g_MenuController->Clear();
}

static void TestVersusPlayers() {
    PrepareSelection(kVersusPlayerMode);
    GameProgress& progress = *GetGameProgress();
    progress.cleared_difficulties = 1;
    g_PlayerInputs[1] = &g_Gamepads[0];
    g_PlayerDevices[1] = 0;
    g_PlayerInputs[1]->Clear();
    g_MatchSetup.random_deck[0] = true;
    CSelect scene;
    assert(scene.track_count == scene.stage_count + 1 && scene.tracks.back() == 34);
    assert(scene.alternate_tracks[6] == 34 && scene.track_slots.back() == 40);
    EnterSelection(scene);
    assert(scene.options[0].horizontal.index == 4 && !g_MatchSetup.random_deck[0]);
    assert(scene.profile_anchors[0]->visible && scene.profile_anchors[1]->visible);
    assert(scene.Update() == kSceneSelect && !scene.allow_join &&
           scene.shared_input.sources.size() == 2);
    InputCounters& first = g_PlayerInputs[0]->held;
    InputCounters& second = g_PlayerInputs[1]->held;
    first.buttons[3] = 1;
    second.buttons[3] = 1;
    assert(scene.Update() == kSceneSelect && scene.state == CSelect::kStages);
    assert(g_MatchSetup.players[0].character == CSelect::kRandom);
    assert(g_MatchSetup.players[1].character == CSelect::kRandom);
    g_MenuController->Clear();
    g_PlayerInputs[1]->Clear();
    second.buttons[1] = 1;
    assert(scene.Update() == kSceneSelect && scene.state == CSelect::kCharacters);
    assert(!scene.ready[0] && !scene.ready[1]);
    assert(g_MatchSetup.players[0].character == kReimu &&
           g_MatchSetup.players[1].character == kReimu);
    assert(scene.Update() == kSceneTitle);
    g_PlayerInputs[1]->Clear();
    first.buttons[2] = 1;
    assert(scene.Update() == kSceneSelect && HasVisibleMenu());
    g_MenuController->Clear();
    scene.Leave(kSceneTitle);
    assert(!HasVisibleMenu());
    SetKeyHeld(DIK_ESCAPE, 1);
    assert(scene.Update() == kSceneTitle);
    SetKeyHeld(DIK_ESCAPE, 0);
    ReleaseDevice(1);
}

static void TestVersusRandom() {
    PrepareSelection(kVersusCpuMode);
    standalone = false;
    GameProgress& progress = *GetGameProgress();
    for (int i = 0; i < kPlayableCharacters; ++i) {
        progress.seen[i] = true;
    }
    for (int i = 1; i < SelectRoster::kFullCount; ++i) {
        progress.UnlockStage(g_SelectRoster.full_stages[i]);
    }
    CSelect scene;
    assert(scene.character_count == kPlayableCharacters && scene.stage_count == 21);
    assert(scene.track_count == 30 && scene.characters[0] == kSuika);
    EnterSelection(scene);
    MatchSetup& setup = g_MatchSetup;
    for (unsigned seed = 0; seed < 32; ++seed) {
        SeedRandom(seed);
        int character = RandomRange(scene.character_count);
        int deck = RandomRange(CSelect::kDeckSlots);
        int stage = RandomRange(scene.stage_count - 1) + 1;
        int track = scene.tracks[stage];
        if (scene.alternate_tracks[stage] >= 0 && RandomRange(2)) {
            track = scene.alternate_tracks[stage];
        }
        unsigned next = RandomU32();
        SeedRandom(seed);
        setup.players[0].character = CSelect::kRandom;
        setup.players[1].character = scene.characters[character];
        setup.players[1].palette = 0;
        scene.stage_cursor.index = scene.track_cursor.index = 0;
        scene.ResolveRandomChoices();
        assert(setup.players[0].character == setup.players[1].character &&
               setup.players[0].palette == 1);
        assert(!setup.players[1].palette && setup.players[0].deck_slot == deck);
        assert(setup.random_character[0] && setup.random_deck[0] && !setup.random_character[1]);
        assert(setup.random_stage && setup.random_track);
        assert(setup.stage == scene.stages[stage] && setup.music == track);
        assert(RandomU32() == next);
    }
    standalone = true;
}

static void TestVersusSelect() {
    standalone = true;
    TestVersusCpu();
    TestVersusPlayers();
    TestVersusRandom();
}
