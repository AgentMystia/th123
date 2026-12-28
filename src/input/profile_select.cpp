#include "input/profile_select.h"
#include "input/controls.h"
#include "input/profile.h"
#include "input/direct_input.h"
#include "input/profile_keys.h"
#include "core/sound.h"
#include "game/match.h"
#include "game/mode.h"
#include "io/profiles.h"

bool CMenuSelect::UpdateCommands() {
    guides[0].visible = true;
    const InputCounters& held = g_MenuController->held;
    if (cursor.Update()) {
        PlaySystemSound(kMenuMove);
    }
    for (int i = 0; i < kCommandCount; ++i) {
        commands[i]->SetColor(0xffffffff);
    }

    if (held.buttons[0] == 1) {
        PlaySystemSound(kMenuConfirm);
        unknown_05 = 0;
        switch (cursor.index) {
        case kFirstProfile:
            state = kProfiles;
            player = 0;
            break;
        case kSecondProfile:
            state = kProfiles;
            player = 1;
            break;
        case kFirstDeck:
            OpenMenu(new CProfileCharacterSelect(Profile(0)));
            player = 0;
            break;
        case kSecondDeck:
            OpenMenu(new CProfileCharacterSelect(Profile(1)));
            player = 1;
            break;
        case kFirstKeys:
            OpenMenu(new CProfileKeyConfig(Profile(0), 0));
            break;
        case kSecondKeys:
            if (GameMode() == kVersusPlayerMode) {
                OpenMenu(new CProfileKeyConfig(Profile(1), 1));
            } else {
                OpenMenu(new CProfileKeyConfig(Profile(1), -1));
            }
            break;
        case kOptions:
            g_RequestedMenu = 2;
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

bool CMenuSelect::UpdateProfiles() {
    guides[1].visible = true;
    for (int i = 0; i < kCommandCount; ++i) {
        if (cursor.index == i) {
            commands[i]->SetColor(0xffffffff);
        } else {
            commands[i]->SetColor(0xff808080);
        }
    }
    std::string file_name;
    std::string display_name;
    switch (UpdateProfileList(file_name, display_name)) {
    case kDialogAccepted:
        if (!Profile(player)->Load(file_name.c_str())) {
            break;
        }
        if (player == 0) {
            Profile(0)->CreateNameTexture(160, 160, 255);
        } else {
            Profile(player)->CreateNameTexture(255, 128, 128);
        }
        ReleaseDevice(player);
        if (player == 0) {
            AssignDevice(0, false);
        } else if (player == 1) {
            AssignDevice(1, true);
        }
        SavePlayerSelection();
        state = kCommands;
        break;
    case kDialogCanceled:
        state = kCommands;
        break;
    }
    return true;
}

bool CMenuSelect::Update() {
    for (int i = 0; i < 2; ++i) {
        guides[i].Update();
        guides[i].visible = false;
    }
    switch (state) {
    case kCommands:
        return UpdateCommands();
    case kProfiles:
        return UpdateProfiles();
    }
    return true;
}

void CMenuSelect::Draw() {
    if (state == kProfiles) {
        DrawProfileList(true);
    } else {
        DrawProfileList(false);
        CDesignSprite* command = commands[cursor.index];
        DrawMenuCursor(command->position.x, command->position.y + 5.0f, 256.0f);
    }
    design.Draw();
    guides[0].Draw();
    guides[1].Draw();
}
