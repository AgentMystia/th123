#pragma once

static int unlock_refreshes;
static int arcade_starts;
static int versus_starts;

void GameProgress::RefreshUnlocks() {
    ++unlock_refreshes;
}

void PrepareVersusMatch(int argument) {
    assert(!argument);
    if (GameMode() == kArcadeMode) {
        ++arcade_starts;
    } else {
        assert(GameMode() == kVersusCpuMode || GameMode() == kVersusPlayerMode ||
               GameMode() == kHostMode || GameMode() == kClientMode);
        ++versus_starts;
    }
}

static void TestStoryClears() {
    GameProgress& progress = *GetGameProgress();
    int saves = progress_saves;
    SetReplayMode(2);
    progress.CompleteStory(kChirno, 1);
    assert(!progress.cleared_difficulties && !progress.story_clears[kChirno]);
    assert(!unlock_refreshes && progress_saves == saves);
    SetReplayMode(0);
    progress.CompleteStory(kChirno, 1);
    progress.CompleteStory(kSanae, 2);
    assert(progress.cleared_difficulties == 6 && progress.story_clears[kChirno] == 2);
    assert(progress.story_clears[kSanae] == 4 && unlock_refreshes == 2 && progress_saves == saves + 2);
}

static void TestScenarioDraw(CSelectScenario& scene) {
    AttachDevice();
    int ends = g_Log.ends;
    g_Log.draw_count = 0;
    g_Log.begin_result = E_FAIL;
    assert(!scene.Draw() && !g_Log.draw_count && g_Log.ends == ends);
    g_Log.begin_result = D3D_OK;
    drawing_scenario = &scene;
    assert(scene.Draw() && g_Log.ends == ends + 1);
    drawing_scenario = NULL;
    assert(deck_icons == 1 && DrawsForTexture(scene.clear_texture) == 1);
    assert(DrawsForTexture(scene.difficulty_textures[1]) == 1);
    assert(DrawsForTexture(scene.portrait_texture) == 1);
    assert(DrawsForTexture(scene.name_textures[kSanae]) == 4);
    assert(DrawsForTexture(scene.name_textures[kChirno]) == 3);
}

static void TestStorySelect() {
    g_GameMode = kStoryMode;
    GameProgress& progress = *GetGameProgress();
    progress.story_enabled[kChirno] = true;
    progress.story_enabled[kMeirin] = false;
    MatchSetup& setup = g_MatchSetup;
    setup.difficulty = 0;
    setup.players[0].character = kReimu;
    setup.players[0].palette = 3;
    setup.players[0].deck_slot = 0;
    CSelectScenario scene;
    assert(scene.count == 2 && scene.characters[0] == kSanae && scene.characters[1] == kChirno);
    scene.Enter(kSceneTitle);
    assert(scene.state == CSelectScenario::kCharacter && scene.input == g_MenuController);
    assert(setup.players[0].character == kSanae && !setup.players[0].palette);
    assert(scene.labels[0]->visible && scene.labels[2]->visible && !scene.labels[1]->visible);
    InputCounters& held = g_MenuController->held;
    held.buttons[2] = 1;
    assert(scene.Update() == kSceneSelectScenario && HasVisibleMenu());
    g_MenuController->Clear();
    assert(scene.Update() == kSceneSelectScenario);
    g_RequestedMenu = kSceneTitle;
    assert(scene.Update() == kSceneTitle);
    g_RequestedMenu = kNoMenu;
    scene.Leave(kSceneTitle);
    assert(!HasVisibleMenu());

    TextureHandle first = scene.portrait_texture;
    held.vertical = 1;
    assert(scene.Update() == kSceneSelectScenario && setup.players[0].character == kChirno);
    assert(!textures[first].live && scene.slide_frames == 10 && scene.slide_offset == 1);
    g_MenuController->Clear();
    held.buttons[0] = 1;
    assert(scene.Update() == kSceneSelectScenario && scene.state == CSelectScenario::kOptions);
    assert(scene.slide_frames == 9 && scene.slide_offset < 1);
    g_MenuController->Clear();
    held.horizontal = 1;
    assert(scene.Update() == kSceneSelectScenario && setup.difficulty == 1);
    held.vertical = 1;
    held.horizontal = -1;
    assert(scene.Update() == kSceneSelectScenario && setup.players[0].deck_slot == 3);
    assert(scene.guides[1].visible && !scene.guides[0].visible);
    TestScenarioDraw(scene);
    g_MenuController->Clear();
    held.buttons[1] = 1;
    assert(scene.Update() == kSceneSelectScenario && scene.state == CSelectScenario::kCharacter);
    assert(scene.Update() == kSceneTitle && last_cue == kMenuCancel);
    g_MenuController->Clear();
    held.buttons[0] = 1;
    assert(scene.Update() == kSceneSelectScenario && scene.state == CSelectScenario::kOptions);
    assert(scene.Update() == kSceneLoading && story_starts == 1 && last_cue == 61);
    g_MenuController->Clear();
}

static void TestArcadeSelect() {
    g_GameMode = kArcadeMode;
    GameProgress& progress = *GetGameProgress();
    for (int i = 0; i < kPlayableCharacters; ++i) {
        progress.seen[i] = i == kReimu || i == kChirno;
    }
    int tracks = title_tracks;
    CSelectScenario scene;
    scene.Enter(kSceneBattle);
    assert(scene.count == 2 && scene.characters[0] == kReimu && scene.characters[1] == kChirno);
    assert(title_tracks == tracks + 1 && scene.labels[1]->visible && !scene.labels[2]->visible);
    assert(scene.character_cursor.index == 1 && scene.deck_cursor.index == 3);
    SetKeyHeld(DIK_ESCAPE, 1);
    assert(scene.Update() == kSceneTitle);
    SetKeyHeld(DIK_ESCAPE, 0);
    g_MenuController->held.buttons[0] = 1;
    assert(scene.Update() == kSceneSelectScenario && scene.state == CSelectScenario::kOptions);
    assert(scene.Update() == kSceneLoading && arcade_starts == 1);
    g_MenuController->Clear();
}

static void TestScenarioSelect() {
    g_MenuController->Clear();
    g_PlayerInputs[0] = g_MenuController;
    g_RequestedMenu = kNoMenu;
    int fades = title_fades;
    testing_selection = true;
    TestStorySelect();
    TestArcadeSelect();
    testing_selection = false;
    assert(title_fades == fades + 2 && !HasVisibleMenu());
}
