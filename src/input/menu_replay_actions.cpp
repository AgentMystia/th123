#include "input/menu_replay.h"
#include "replay/replay.h"
#include "core/sound.h"

bool CMenuReplay::UpdatePlayback() {
    InputCounters& held = g_MenuController->held;
    if (held.horizontal == 1) {
        PlaySystemSound(kMenuMove);
        file_cursor.PageDown();
        UpdatePath();
    } else if (held.horizontal == -1) {
        PlaySystemSound(kMenuMove);
        file_cursor.PageUp();
        UpdatePath();
    } else if (file_cursor.Update()) {
        PlaySystemSound(kMenuMove);
        UpdatePath();
    }
    if (held.buttons[0] == 1) {
        if (files.IsDirectory(file_cursor.index)) {
            PlaySystemSound(kMenuConfirm);
            parents.push_back(file_cursor.index);
            files.EnterDirectory(file_cursor.index);
            Refresh();
        } else if (files.Name(file_cursor.index)) {
            char full[MAX_PATH];
            FormatPath(full);
            if (CurrentReplay()->Load(full)) {
                PlaySystemSound(kMenuConfirm);
                g_RequestedMenu = 6;
            }
        }
        return true;
    }
    if (held.buttons[1] == 1) {
        PlaySystemSound(kMenuCancel);
        if (files.BackToParent()) {
            state = kChooseCommand;
            commands[kDelete]->SetColor(0xffffffff);
            commands[kBack]->SetColor(0xffffffff);
        } else {
            file_cursor.index = parents.back();
            parents.pop_back();
            Refresh();
        }
    }
    return true;
}

bool CMenuReplay::UpdateDelete() {
    InputCounters& held = g_MenuController->held;
    switch (deletion) {
    case kBrowsing:
        // In deletion mode the vertical step also runs after a horizontal page step.
        if (held.horizontal == 1) {
            PlaySystemSound(kMenuMove);
            file_cursor.PageDown();
        } else if (held.horizontal == -1) {
            PlaySystemSound(kMenuMove);
            file_cursor.PageUp();
        }
        if (file_cursor.Update()) {
            PlaySystemSound(kMenuMove);
        }
        if (held.buttons[0] == 1) {
            PlaySystemSound(kMenuConfirm);
            if (files.IsDirectory(file_cursor.index)) {
                parents.push_back(file_cursor.index);
                files.EnterDirectory(file_cursor.index);
                Refresh();
            } else if (files.Name(file_cursor.index)) {
                ShowConfirmation("削除しますか？", false);
                deletion = kConfirming;
            }
        } else if (held.buttons[1] == 1) {
            PlaySystemSound(kMenuCancel);
            if (files.BackToParent()) {
                state = kChooseCommand;
                commands[kPlay]->SetColor(0xffffffff);
                commands[kBack]->SetColor(0xffffffff);
            } else {
                file_cursor.index = parents.back();
                parents.pop_back();
                Refresh();
            }
        }
        break;
    case kConfirming:
        switch (UpdateConfirmation()) {
        case kDialogCanceled:
        case kDialogNo:
            deletion = kBrowsing;
            break;
        case kDialogYes:
            char full[MAX_PATH];
            FormatPath(full);
            if (DeleteFileA(full)) {
                ShowMessage("削除しました");
                Refresh();
            } else {
                ShowMessage("削除に失敗しました");
            }
            deletion = kMessage;
            break;
        }
        break;
    case kMessage:
        if (UpdateMessage() != kDialogWaiting) {
            deletion = kBrowsing;
        }
        break;
    }
    return true;
}
