#pragma once

#include "framework/scenes.h"
#include "game/mode.h"
#include "input/title_menus.h"
#include "sound/track.h"
#include "io/text_resource.h"

Application::Application() : running(true), current(0), pending(0) {}
Application g_Application;

static const char* opening_source = "bgm:fixture\nnotify:0\nend:10000";
static int track_cues;
static int track_starts;
static int title_tracks;
static int select_tracks;
static int title_fades;
static int network_closes;

// Supply the title scene with a windowless application and inert external services.
ApplicationSettings::ApplicationSettings() {}

void CloseNetwork() {
    ++network_closes;
}

void CueStageTrack(const char* path) {
    assert(!strcmp(path, "fixture"));
    ++track_cues;
}

void PlayStageTrack(const char* path) {
    if (!path) {
        ++track_starts;
        return;
    }
    if (!strcmp(path, "data/bgm/select.ogg")) {
        ++select_tracks;
        return;
    }
    assert(!strcmp(path, "data/bgm/op2.ogg"));
    ++title_tracks;
}

void FadeOutStageTrack(int duration, int delay) {
    assert(duration == 1000 && !delay);
    ++title_fades;
}

bool __fastcall TextResource::Load(const char* path) {
    assert(!strcmp(path, "data/scene/opening/opening.txt"));
    if (!opening_source) {
        return false;
    }
    size = static_cast<unsigned>(strlen(opening_source));
    text = new char[size + 1];
    memcpy(text, opening_source, size + 1);
    return true;
}

CMenuConnect::CMenuConnect() {}
CMenuConnect::~CMenuConnect() {}
void CMenuConnect::OnResume() {}
bool CMenuConnect::Update() { return false; }
void CMenuConnect::Draw() {}

CMenuMusic::CMenuMusic() {}
CMenuMusic::~CMenuMusic() {}
bool CMenuMusic::Update() { return false; }
void CMenuMusic::Draw() {}

static void TestTitleDraw(CTitle& title) {
    AttachDevice();
    title.design.cursor = title.design.objects.end();
    g_Log.draw_count = 0;
    int ends = g_Log.ends;
    g_Log.begin_result = E_FAIL;
    assert(!title.Draw() && !g_Log.draw_count && g_Log.ends == ends);
    g_Log.begin_result = D3D_OK;
    drawing_title = &title;
    assert(title.Draw() && g_Log.ends == ends + 1);
    drawing_title = NULL;
    assert(title_rows == CTitle::kCommandCount + 1 && g_Renderer.state.filter == kFilterPoint);
    assert(DrawsForTexture(title.layer_textures[0]) == 1);
    assert(DrawsForTexture(title.layer_textures[1]) == 3);
    assert(DrawsForTexture(title.layer_textures[2]) == 1);
    assert(DrawsForTexture(title.layer_textures[3]) == 2);
    assert(DrawsForTexture(title.layer_textures[4]) == 2);
    assert(DrawsForTexture(title.gear_texture) == 2);
    assert(FindDraw(title.gear_texture).vertices[0].color == 0xff000000);
}

static void TestTitleStart(CTitle& title) {
    assert(title.fade == g_Application.fade && title.state == CTitle::kOpening);
    assert(title.cursor.axis == &MenuCounters()->vertical && title.cursor.count == 12);
    assert(title.highlight->visible && title.highlight->offset.y == 65535.0f);
    assert(title.label_anchor->offset.x == -160.0f && title.row_height == 24.0f);
    title.Enter(kSceneLogo);
    assert(track_cues == 1 && title.opening.notification && network_closes == 1 && !title_tracks);
    TestTitleDraw(title);
    title.layer_anchors[1]->offset.x = 512.0f;
    title.layer_anchors[3]->offset.x = 640.0f;
    title.layer_anchors[4]->offset.x = 768.0f;
    assert(title.Update() == kSceneTitle && title.frame == 1 && !title.opening.notification);
    for (int layer = 1; layer < 5; ++layer) {
        assert(title.layer_anchors[layer]->offset.x < 1.0f);
    }
    title.opening.duration = 0;
    assert(title.Update() == kSceneTitle && title.state == CTitle::kPrompt && !title.slide);
    g_MenuController->held.buttons[0] = 1;
    assert(title.Update() == kSceneTitle && title.state == CTitle::kCommands && last_cue == 61);
    g_MenuController->Clear();
    for (int i = 0; i < CTitle::kSlideFrames; ++i) {
        assert(title.Update() == kSceneTitle);
        if (i == 7) {
            assert(title.headings[0]->offset.x == 20.0f && title.label_anchor->offset.x == -120.0f);
        }
    }
    assert(title.panel->visible && title.panel->offset.x == 0.0f);
    assert(title.headings[1]->offset.x == 80.0f && title.highlight->offset.y < 65535.0f);
}

static void TestTitleCommands(CTitle& title) {
    InputCounters& held = g_MenuController->held;
    held.vertical = -1;
    assert(title.Update() == kSceneTitle && last_cue == 59 && title.cursor.index == CTitle::kExit);
    held.vertical = 0;
    held.buttons[0] = 1;
    assert(title.Update() == -1);
    for (int command = CTitle::kStory; command <= CTitle::kPractice; ++command) {
        title.cursor.index = command;
        if (command == CTitle::kConnect) {
            continue;
        }
        assert(title.Update() == (command < 2 ? kSceneSelectScenario : kSceneSelect));
        assert(title_mode == (command == CTitle::kPractice ? kPracticeMode : command));
        assert(title_replay_mode == (command != CTitle::kArcade && command != CTitle::kPractice));
    }
    title.cursor.index = CTitle::kConfig;
    assert(title.Update() == kSceneTitle && g_Menus.size() == 1);
    g_MenuController->Clear();
    title.Leave(kSceneSelect);
    assert(!HasVisibleMenu());
    title.Enter(kSceneSelect);
    assert(HasVisibleMenu() && title_tracks == 1);
    int cursor = title.cursor.index;
    held.vertical = 1;
    assert(title.Update() == kSceneTitle && title.cursor.index == cursor);
    PopMenu();
    held.vertical = 0;
    held.buttons[1] = 1;
    assert(title.Update() == kSceneTitle && title.cursor.index == CTitle::kExit);
    g_MenuController->Clear();

    g_RequestedMenu = kSceneLoading;
    g_ActiveMenu = 3;
    g_Replay.header.mode = kStoryMode;
    assert(title.Update() == kSceneLoading && title_mode == kStoryMode && title_replay_mode == 2);
    g_Replay.header.mode = kScenarioMode;
    assert(title.Update() == kSceneLoading && title_mode == kScenarioMode);
    g_Replay.header.mode = kArcadeMode;
    assert(title.Update() == kSceneLoading && title_mode == kVersusPlayerMode);
    g_ActiveMenu = 7;
    g_Replay.header.mode = kStoryMode;
    assert(title.Update() == kSceneLoading && title_mode == kVersusPlayerMode && title_fades == 4);
    g_RequestedMenu = kNoMenu;
}

static void TestTitle() {
    g_MenuController->Clear();
    g_RequestedMenu = kNoMenu;
    g_GameMode = kStoryMode;
    SetReplayMode(0);
    testing_title = true;
    {
        CTitle title;
        assert(title.cursor.index == CTitle::kStory);
        TestTitleStart(title);
        TestTitleCommands(title);
    }
    assert(!HasVisibleMenu());
    {
        g_GameMode = kScenarioMode;
        CTitle returned;
        assert(returned.cursor.index == CTitle::kResults);
        returned.Enter(kSceneEnding);
        assert(returned.after_ending && returned.state == CTitle::kPrompt);
        for (int frame = 0; frame < 300; ++frame) {
            assert(returned.Update() == kSceneTitle && !HasVisibleMenu());
        }
        assert(returned.Update() == kSceneTitle && HasVisibleMenu());
        assert(!returned.after_ending && g_Menus.size() == 1);
        g_RequestedMenu = kSceneTitle;
        assert(returned.Update() == kSceneTitle && !HasVisibleMenu());
        assert(title_tracks == 2);
    }
    {
        SetReplayMode(2);
        CTitle replay;
        assert(replay.cursor.index == CTitle::kReplay);
        replay.Enter(kSceneSelectScenario);
        assert(title_tracks == 2 && replay.state == CTitle::kCommands);
    }
    testing_title = false;
}
