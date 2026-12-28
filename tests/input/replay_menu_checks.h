#pragma once

#include "input/menu_replay.h"
#include "io/game_config.h"
#include "replay/replay.h"

static bool playback_available;
static int load_requests;

Replay* CurrentReplay() {
    return &g_Replay;
}

static bool standalone = true;

bool IsStandalone() {
    return standalone;
}

unsigned int GameVersion() {
    return 0x110a;
}

unsigned int Replay::ReadVersion(const char* path) const {
    assert(!strncmp(path, "replay/", 7));
    return GameVersion();
}

bool Replay::Load(const char* path) {
    assert(!strcmp(path, "replay/sub/child.rep"));
    ++load_requests;
    return playback_available;
}

static void AddReplayFile(const char* path) {
    HANDLE file = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_NEW, 0, NULL);
    assert(file != INVALID_HANDLE_VALUE && CloseHandle(file));
}

static void TestEmptyReplayList() {
    CMenuReplay menu;
    assert(menu.files.Count() == 0 && menu.file_cursor.count == 1);
    assert(menu.file_cursor.visible == 12 && !menu.path_texture);
    InputCounters& held = g_MenuController->held;
    held.buttons[0] = 1;
    assert(menu.Update() && menu.state == CMenuReplay::kChooseCommand);
    held.vertical = 1;
    assert(menu.Update() && menu.state == CMenuReplay::kChooseCommand);
    assert(!menu.Update() && menu.command_cursor.index == CMenuReplay::kBack);
    g_MenuController->Clear();
}

static void TestPlaybackChoice(CMenuReplay& menu) {
    assert(g_ActiveMenu == 3 && g_RequestedMenu == kNoMenu);
    assert(menu.files.Count() == 2 && menu.files.IsDirectory(0));
    assert(menu.files.FindName("MATCH.REP") == 1);
    assert(menu.files.FindName("nonexistent.rep") == -1);
    assert(menu.files.CurrentDirectory() == "replay" && replay_label == "sub");

    InputCounters& held = g_MenuController->held;
    held.buttons[0] = 1;
    assert(menu.Update() && menu.state == CMenuReplay::kChooseReplay);
    assert(menu.commands[1]->sprite.vertices[0].color == 0xff808080);
    assert(menu.Update() && menu.parents.size() == 1);
    assert(menu.files.CurrentDirectory() == "replay/sub" && replay_label == "sub/child.rep");
    assert(menu.guides[1].visible && !menu.guides[0].visible);
    assert(menu.Update() && load_requests == 1 && g_RequestedMenu == kNoMenu);
    playback_available = true;
    assert(menu.Update() && load_requests == 2 && g_RequestedMenu == 6);
    menu.OnResume();
    assert(g_RequestedMenu == kNoMenu);

    held.buttons[0] = 0;
    held.buttons[1] = 1;
    assert(menu.Update() && menu.parents.empty() && menu.state == CMenuReplay::kChooseReplay);
    assert(menu.files.CurrentDirectory() == "replay" && replay_label == "sub");
    held.buttons[1] = 0;
    held.vertical = 1;
    assert(menu.Update() && menu.file_cursor.index == 1 && replay_label == "match.rep");
    held.vertical = 0;
    held.buttons[1] = 1;
    assert(menu.Update() && menu.state == CMenuReplay::kChooseCommand);
    assert(menu.commands[1]->sprite.vertices[0].color == 0xffffffff);
    g_MenuController->Clear();
}

static void TestReplayDeletion(CMenuReplay& menu) {
    // Only files just created in the test runner's disposable directory are reachable here.
    InputCounters& held = g_MenuController->held;
    held.vertical = 1;
    held.buttons[0] = 1;
    assert(menu.Update() && menu.state == CMenuReplay::kChooseDeletion);
    held.vertical = 0;
    assert(menu.Update() && menu.deletion == CMenuReplay::kConfirming);
    assert(g_DialogCursor.index == 1);
    assert(menu.Update() && menu.deletion == CMenuReplay::kBrowsing);
    assert(GetFileAttributesA("replay/match.rep") != INVALID_FILE_ATTRIBUTES);
    assert(menu.Update() && menu.deletion == CMenuReplay::kConfirming);
    held.horizontal = -1;
    assert(menu.Update() && g_DialogCursor.index == 0);
    held.horizontal = 0;
    assert(menu.Update() && menu.deletion == CMenuReplay::kMessage);
    assert(menu.files.Count() == 1 && menu.file_cursor.index == 0);
    assert(GetFileAttributesA("replay/match.rep") == INVALID_FILE_ATTRIBUTES);
    assert(GetFileAttributesA("replay/sub/child.rep") != INVALID_FILE_ATTRIBUTES);
    assert(menu.Update() && menu.deletion == CMenuReplay::kBrowsing);
    assert(menu.Update() && menu.parents.size() == 1);
    assert(menu.files.CurrentDirectory() == "replay/sub");
    held.buttons[0] = 0;
    held.buttons[1] = 1;
    assert(menu.Update() && menu.parents.empty());
    assert(menu.Update() && menu.state == CMenuReplay::kChooseCommand);
    g_MenuController->Clear();
    SetKeyHeld(DIK_ESCAPE, 1);
    assert(!menu.Update());
    SetKeyHeld(DIK_ESCAPE, 0);
}

static void TestReplayMenu() {
    browsing_replays = true;
    g_MenuController->Clear();
    assert(CreateDirectoryA("replay", NULL));
    TestEmptyReplayList();
    assert(CreateDirectoryA("replay/sub", NULL));
    AddReplayFile("replay/sub/child.rep");
    AddReplayFile("replay/match.rep");
    // Refresh gives a valid previous index priority over the last replay name.
    g_Replay.filename = "match.rep";
    CMenuReplay menu;
    TestPlaybackChoice(menu);
    TestReplayDeletion(menu);
    browsing_replays = false;
}
