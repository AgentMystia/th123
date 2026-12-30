#pragma once

#include "ime_checks.h"
#include "input/profile_menu.h"

static int reloads;

void ReloadPlayerProfiles() {
    ++reloads;
}

static void ProfileButton(CProfileMenu& menu, int button) {
    g_MenuController->held.buttons[button] = 1;
    assert(menu.Update());
    g_MenuController->Clear();
}

static void ChooseProfileAction(CProfileMenu& menu, CProfileMenu::Command command,
                                CProfileMenu::State expected) {
    assert(menu.state == CProfileMenu::kCommands);
    menu.cursor.index = command;
    ProfileButton(menu, 0);
    assert(last_cue == kMenuConfirm && menu.state == expected);
    assert(menu.step == CProfileMenu::kChoose && menu.guides[0].visible);
}

static void SelectProfileFile(CProfileMenu& menu, const char* name) {
    assert(g_ProfileList.Contains(name));
    g_ProfileCursor.index = g_ProfileList.FindName(name);
    ProfileButton(menu, 0);
    assert(menu.file_name == name);
}

static void EnterProfileName(CProfileMenu& menu, const char* name) {
    assert(g_Ime.active && menu.name_box->visible);
    g_Ime.SetText(name);
    AcceptImeInput();
    assert(menu.Update() && last_cue == kMenuConfirm);
    assert(!g_Ime.active && !menu.name_box->visible && menu.new_name == name);
}

static void ConfirmProfileAction(CProfileMenu& menu) {
    assert(menu.step == CProfileMenu::kConfirm && g_DialogCursor.index == 1);
    g_MenuController->held.horizontal = -1;
    assert(menu.Update() && g_DialogCursor.index == 0);
    g_MenuController->Clear();
    ProfileButton(menu, 0);
    assert(menu.guides[3].visible);
}

static void TestProfileEditors(CProfileMenu& menu) {
    menu.profile.keyboard = Profile(0)->keyboard;
    menu.profile.controller.control_option = 0;
    ChooseProfileAction(menu, CProfileMenu::kDeck, CProfileMenu::kEditingDeck);
    load_succeeds = false;
    SelectProfileFile(menu, "example.pf");
    assert(g_Menus.empty() && menu.guides[4].visible);
    assert(menu.commands[CProfileMenu::kDeck]->sprite.vertices[0].color == 0xffffffff);
    assert(menu.commands[CProfileMenu::kKeys]->sprite.vertices[0].color == 0xff808080);
    load_succeeds = true;
    SelectProfileFile(menu, "example.pf");
    assert(g_Menus.size() == 1);
    CProfileCharacterSelect* grid = static_cast<CProfileCharacterSelect*>(g_Menus.back());
    assert(grid->profile == &menu.profile);
    PopMenu();
    ProfileButton(menu, 1);
    ChooseProfileAction(menu, CProfileMenu::kKeys, CProfileMenu::kEditingKeys);
    SelectProfileFile(menu, "example.pf");
    assert(g_Menus.size() == 1);
    CProfileKeyConfig* keys = static_cast<CProfileKeyConfig*>(g_Menus.back());
    assert(keys->profile == &menu.profile && keys->player == -1);
    PopMenu();
    ProfileButton(menu, 1);
    assert(menu.state == CProfileMenu::kCommands);
}

static void TestProfileCreation(CProfileMenu& menu) {
    ChooseProfileAction(menu, CProfileMenu::kCreate, CProfileMenu::kCreating);
    EnterProfileName(menu, "");
    assert(menu.state == CProfileMenu::kCommands && !creation_attempts);
    ChooseProfileAction(menu, CProfileMenu::kCreate, CProfileMenu::kCreating);
    assert(menu.Update() && menu.state == CProfileMenu::kCreating);
    assert(menu.guides[1].visible && menu.name_box->visible && g_Ime.active);
    g_Ime.SetActive(false);
    assert(menu.Update() && menu.state == CProfileMenu::kCommands);
    assert(last_cue == kMenuCancel && !menu.name_box->visible && !creation_attempts);

    const char* invalid[] = { "a/b", "a\\b" };
    for (int i = 0; i < 2; ++i) {
        ChooseProfileAction(menu, CProfileMenu::kCreate, CProfileMenu::kCreating);
        EnterProfileName(menu, invalid[i]);
        assert(menu.step == CProfileMenu::kFailure && !creation_attempts);
        ProfileButton(menu, 1);
        assert(menu.state == CProfileMenu::kCommands && !g_DialogBox->visible);
    }
    ChooseProfileAction(menu, CProfileMenu::kCreate, CProfileMenu::kCreating);
    EnterProfileName(menu, "EXAMPLE");
    assert(menu.step == CProfileMenu::kConfirm && g_DialogCursor.index == 1);
    ProfileButton(menu, 0);
    assert(menu.state == CProfileMenu::kCommands && !creation_attempts);

    ChooseProfileAction(menu, CProfileMenu::kCreate, CProfileMenu::kCreating);
    EnterProfileName(menu, "example");
    ConfirmProfileAction(menu);
    assert(menu.step == CProfileMenu::kFailure && creation_attempts == 1);
    ProfileButton(menu, 0);
    ChooseProfileAction(menu, CProfileMenu::kCreate, CProfileMenu::kCreating);
    EnterProfileName(menu, "fresh");
    assert(menu.step == CProfileMenu::kSuccess && creation_attempts == 2);
    assert(g_ProfileList.Contains("fresh.pf") && g_ProfileCursor.count == 2);
    ProfileButton(menu, 0);
}

static void TestProfileFiles(CProfileMenu& menu) {
    ChooseProfileAction(menu, CProfileMenu::kCopy, CProfileMenu::kCopying);
    SelectProfileFile(menu, "example.pf");
    ProfileButton(menu, 1);
    assert(menu.step == CProfileMenu::kChoose && g_ProfileList.Count() == 2);
    for (int i = 0; i < 2; ++i) {
        SelectProfileFile(menu, "example.pf");
        ConfirmProfileAction(menu);
        assert(menu.step == CProfileMenu::kSuccess);
        ProfileButton(menu, 0);
        assert(menu.step == CProfileMenu::kChoose);
    }
    assert(g_ProfileList.Contains("example_.pf") && g_ProfileList.Contains("example__.pf"));
    ProfileButton(menu, 1);

    ChooseProfileAction(menu, CProfileMenu::kDelete, CProfileMenu::kDeleting);
    SelectProfileFile(menu, "example_.pf");
    ConfirmProfileAction(menu);
    assert(menu.step == CProfileMenu::kSuccess && !g_ProfileList.Contains("example_.pf"));
    ProfileButton(menu, 0);
    // Simulate another application removing the selected file before confirmation.
    SelectProfileFile(menu, "example__.pf");
    assert(DeleteFileA("profile/example__.pf"));
    ConfirmProfileAction(menu);
    assert(menu.step == CProfileMenu::kFailure);
    ProfileButton(menu, 0);
    ProfileButton(menu, 1);

    ChooseProfileAction(menu, CProfileMenu::kRename, CProfileMenu::kRenaming);
    SelectProfileFile(menu, "fresh.pf");
    assert(menu.step == CProfileMenu::kEnterName && !strcmp(g_Ime.text, "fresh"));
    EnterProfileName(menu, "FrEsH");
    assert(menu.step == CProfileMenu::kChoose);
    SelectProfileFile(menu, "fresh.pf");
    EnterProfileName(menu, "a/b");
    assert(menu.step == CProfileMenu::kFailure);
    ProfileButton(menu, 0);
    SelectProfileFile(menu, "fresh.pf");
    EnterProfileName(menu, "example");
    ProfileButton(menu, 1);
    assert(menu.step == CProfileMenu::kChoose);
    SelectProfileFile(menu, "fresh.pf");
    EnterProfileName(menu, "renamed");
    assert(menu.step == CProfileMenu::kSuccess && g_ProfileList.Count() == 2);
    assert(g_ProfileList.Contains("renamed.pf") && !g_ProfileList.Contains("fresh.pf"));
    ProfileButton(menu, 1);
    ProfileButton(menu, 1);
    assert(menu.state == CProfileMenu::kCommands);
}

static void TestProfileMenu() {
    g_MenuController->Clear();
    g_MenuInput.active_device = kKeyboardDevice;
    TestTextField();
    TestImeEditing();
    TestImeMessages();
    {
        CProfileMenu menu;
        assert(menu.cursor.count == CProfileMenu::kCommandCount && !menu.cursor.index);
        assert(!menu.name_box->visible && menu.field.limit == 24 && g_Ime.limit == 24);
        assert(g_ProfileList.Count() == 1 && g_ProfileList.Contains("EXAMPLE.PF"));
        TestProfileEditors(menu);
        TestProfileCreation(menu);
        TestProfileFiles(menu);
        menu.cursor.index = CProfileMenu::kBack;
        g_MenuController->held.buttons[0] = 1;
        assert(!menu.Update() && last_cue == kMenuConfirm);
        g_MenuController->Clear();
    }
    assert(reloads == 1);
}
