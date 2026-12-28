#pragma once

#include "input/deck_edit.h"
#include "input/profile_select.h"
#include "input/progress.h"
#include "core/character_name.h"
#include "game/state.h"
#include <list>

extern std::list<Menu*> g_Menus;
static int load_attempts;
static bool load_succeeds;
static int selection_saves;

const char* CharacterName(int id) {
    assert(id >= 0 && id < PlayerProfile::kCharacters);
    return "test";
}

bool PlayerProfile::Load(const char* name) {
    assert(strcmp(name, "example.pf") == 0);
    ++load_attempts;
    if (load_succeeds) {
        file_name = name;
        UpdateDisplayName();
    }
    return load_succeeds;
}

void SavePlayerSelection() {
    ++selection_saves;
}

static void ChooseCommand(CMenuSelect& menu, int command) {
    menu.cursor.index = command;
    g_MenuController->held.buttons[0] = 1;
    assert(menu.Update() && last_cue == kMenuConfirm);
    g_MenuController->Clear();
}

static void TestPlayerChoice(CMenuSelect& menu) {
    InputCounters& held = g_MenuController->held;
    g_MenuInput.active_device = kKeyboardDevice;
    ChooseCommand(menu, CMenuSelect::kFirstProfile);
    assert(menu.state == CMenuSelect::kProfiles && menu.player == 0);
    assert(menu.guides[0].visible && !menu.guides[1].visible);

    // A failed load leaves the list active and does not change device ownership.
    held.buttons[0] = 1;
    assert(menu.Update() && menu.state == CMenuSelect::kProfiles);
    assert(load_attempts == 1 && !selection_saves && !PlayerInput(0));
    assert(menu.guides[1].visible && !menu.guides[0].visible);
    assert(menu.commands[0]->sprite.vertices[0].color == 0xffffffff);
    assert(menu.commands[1]->sprite.vertices[0].color == 0xff808080);
    load_succeeds = true;
    assert(menu.Update() && menu.state == CMenuSelect::kCommands);
    assert(PlayerInput(0) == &g_KeyboardInput && selection_saves == 1);
    assert(Profile(0)->display_name == "example" && name_height == 14);

    // Player two cannot steal the device already used by player one.
    ChooseCommand(menu, CMenuSelect::kSecondProfile);
    assert(menu.player == 1);
    held.buttons[0] = 1;
    assert(menu.Update() && menu.state == CMenuSelect::kCommands);
    assert(PlayerInput(0) && !PlayerInput(1) && selection_saves == 2);
    assert(Profile(1)->display_name == "example" && Profile(1)->name_texture);
    ChooseCommand(menu, CMenuSelect::kSecondProfile);
    held.buttons[1] = 1;
    assert(menu.Update() && last_cue == kMenuCancel && selection_saves == 2);
    assert(menu.state == CMenuSelect::kCommands && load_attempts == 3);
    g_MenuController->Clear();
    ReleaseDevice(0);
}

static void TestCharacterGrid(CMenuSelect& menu) {
    InputCounters& held = g_MenuController->held;
    for (int i = 0; i < 5; ++i) {
        g_GameProgress.characters.push_back(static_cast<CharacterId>(10 + i));
    }
    ChooseCommand(menu, CMenuSelect::kFirstDeck);
    assert(g_Menus.size() == 1);
    CProfileCharacterSelect& grid = *static_cast<CProfileCharacterSelect*>(g_Menus.back());
    assert(grid.profile == Profile(0) && grid.character == 10 && grid.last_row == 1);
    assert(grid.portrait_texture && grid.portrait.vertices[0].color == 0xff808080);
    assert(grid.grid.vertical.count == 3 && grid.grid.horizontal.count == 3);
    unsigned old_portrait = grid.portrait_texture;

    // The incomplete second row wraps between its two valid entries.
    held.vertical = 1;
    assert(grid.Update() && grid.character == 13 && last_cue == kMenuMove);
    assert(!textures[old_portrait].live);
    held.vertical = 0;
    held.horizontal = -1;
    assert(grid.Update() && grid.character == 14 && grid.grid.horizontal.index == 1);
    held.horizontal = 1;
    assert(grid.Update() && grid.character == 13 && grid.grid.horizontal.index == 0);
    held.horizontal = 0;
    PrepareDeckEditor(*grid.profile, grid.character);
    held.buttons[0] = 1;
    assert(grid.Update() && g_Menus.size() == 2);
    CProfileDeckEdit* edit = static_cast<CProfileDeckEdit*>(g_Menus.back());
    assert(edit->profile == grid.profile && edit->character == grid.character);
    assert(edit->portrait == &grid.portrait);
    TestDeckEditor(*edit);
    PopMenu();
    assert(system_color == kNormalCards);
    TestDeckDiscard(*grid.profile, grid.character, grid.portrait);

    held.buttons[0] = 0;
    held.vertical = 1;
    assert(grid.Update() && grid.character == -1 && !grid.portrait_texture);
    held.buttons[0] = 1;
    assert(!grid.Update() && last_cue == kMenuConfirm);
    PopMenu();
    g_MenuController->Clear();

    g_GameProgress.characters.pop_back();
    ChooseCommand(menu, CMenuSelect::kSecondDeck);
    CProfileCharacterSelect* second = static_cast<CProfileCharacterSelect*>(g_Menus.back());
    assert(second->profile == Profile(1) && second->count == 4);
    held.horizontal = 1;
    held.vertical = 1;
    assert(second->Update() && second->character == 13 && !second->grid.horizontal.index);
    held.buttons[1] = 1;
    assert(!second->Update() && last_cue == kMenuCancel);
    PopMenu();
    g_MenuController->Clear();
}

static void TestSelectMenu() {
    assert(CreateDirectoryA("profile", NULL));
    HANDLE file = CreateFileA("profile/example.pf", GENERIC_WRITE, 0, NULL, CREATE_NEW, 0, NULL);
    assert(file != INVALID_HANDLE_VALUE && CloseHandle(file));
    CMenuSelect menu;
    assert(menu.cursor.count == CMenuSelect::kCommandCount && !menu.cursor.index);
    assert(g_ProfileCursor.count == 1 && g_ProfileCursor.visible == CFileList::kRowsPerPage);
    TestPlayerChoice(menu);
    TestCharacterGrid(menu);
    TestRewardRows(menu);

    for (int i = 0; i < 2; ++i) {
        g_GameMode = i ? 3 : 0;
        ChooseCommand(menu, CMenuSelect::kSecondKeys);
        CProfileKeyConfig* keys = static_cast<CProfileKeyConfig*>(g_Menus.back());
        assert(keys->profile == Profile(1) && keys->player == (i ? 1 : -1));
        PopMenu();
    }
    assert(g_Menus.empty());
    ChooseCommand(menu, CMenuSelect::kOptions);
    assert(g_RequestedMenu == 2);
    g_RequestedMenu = kNoMenu;
    g_MenuController->held.vertical = 1;
    g_MenuController->held.buttons[0] = 1;
    assert(!menu.Update() && menu.cursor.index == CMenuSelect::kBack);
    g_MenuController->Clear();
}
