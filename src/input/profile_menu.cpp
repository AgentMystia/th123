#include "input/profile_menu.h"
#include "input/controls.h"
#include "input/direct_input.h"
#include "input/ime.h"
#include "input/profile_keys.h"
#include "input/profile_select.h"
#include "core/sound.h"

bool CProfileMenu::UpdateCommands() {
    InputCounters& held = g_MenuController->held;
    guides[0].visible = true;
    if (cursor.Update()) {
        PlaySystemSound(kMenuMove);
    }
    if (held.buttons[0] == 1) {
        PlaySystemSound(kMenuConfirm);
        step = kChoose;
        switch (cursor.index) {
        case kDeck:
            state = kEditingDeck;
            break;
        case kKeys:
            state = kEditingKeys;
            break;
        case kCreate:
            state = kCreating;
            name_box->visible = true;
            g_Ime.SetActive(true);
            break;
        case kCopy:
            state = kCopying;
            break;
        case kDelete:
            state = kDeleting;
            break;
        case kRename:
            state = kRenaming;
            break;
        case kBack:
            return false;
        }
    } else if (held.buttons[1] == 1 || KeyPressed(DIK_ESCAPE)) {
        PlaySystemSound(kMenuCancel);
        return false;
    }
    return true;
}

bool CProfileMenu::UpdateDeck() {
    guides[4].visible = true;
    switch (UpdateProfileList(file_name, display_name)) {
    case kDialogAccepted:
        if (profile.Load(file_name.c_str())) {
            profile.CreateNameTexture(160, 160, 255);
            OpenMenu(new CProfileCharacterSelect(&profile));
        }
        break;
    case kDialogCanceled:
        state = kCommands;
        break;
    }
    return true;
}

bool CProfileMenu::UpdateKeys() {
    guides[4].visible = true;
    switch (UpdateProfileList(file_name, display_name)) {
    case kDialogAccepted:
        if (profile.Load(file_name.c_str())) {
            PlaySystemSound(kMenuConfirm);
            profile.CreateNameTexture(160, 160, 255);
            OpenMenu(new CProfileKeyConfig(&profile, -1));
        }
        break;
    case kDialogCanceled:
        state = kCommands;
        break;
    }
    return true;
}

bool CProfileMenu::Update() {
    if (state == kCommands) {
        for (int i = 0; i < kCommandCount; ++i) {
            commands[i]->SetColor(0xffffffff);
        }
    } else {
        for (int i = 0; i < kCommandCount; ++i) {
            if (cursor.index == i) {
                commands[i]->SetColor(0xffffffff);
            } else {
                commands[i]->SetColor(0xff808080);
            }
        }
    }
    for (int i = 0; i < kGuideCount; ++i) {
        guides[i].Update();
        guides[i].visible = false;
    }
    switch (state) {
    case kCommands:
        return UpdateCommands();
    case kCreating:
        return UpdateCreate();
    case kEditingDeck:
        return UpdateDeck();
    case kCopying:
        return UpdateCopy();
    case kDeleting:
        return UpdateDelete();
    case kRenaming:
        return UpdateRename();
    case kEditingKeys:
        return UpdateKeys();
    }
    return true;
}

void CProfileMenu::Draw() {
    if (state == kCommands || state == kCreating) {
        DrawProfileList(false);
        DrawMenuCursor(commands[cursor.index]->position.x,
                       commands[cursor.index]->position.y + 5.0f, 256.0f);
    } else {
        DrawProfileList(true);
    }
    design.Draw();
    field.Draw(name_box->position.x + 116.0f, name_box->position.y + 25.0f);
    for (int i = 0; i < kGuideCount; ++i) {
        guides[i].Draw();
    }
    DrawDialog();
}
