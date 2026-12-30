#include "input/profile_menu.h"
#include "input/file_list.h"
#include "input/ime.h"
#include "core/sound.h"

bool CProfileMenu::UpdateCreate() {
    switch (step) {
    case kChoose: {
        guides[1].visible = true;
        signed char result = field.Update();
        if (result > 0) {
            PlaySystemSound(kMenuConfirm);
            name_box->visible = false;
            field.Read(new_name);
            if (new_name == "") {
                state = kCommands;
            } else {
                new_file = new_name + ".pf";
                if (g_ProfileList.Contains(new_file)) {
                    message = new_name + " に上書きしますか？";
                    ShowConfirmation(message.c_str(), false);
                    step = kConfirm;
                } else {
                    step = CreateProfile() ? kSuccess : kFailure;
                }
            }
        } else if (result < 0) {
            PlaySystemSound(kMenuCancel);
            name_box->visible = false;
            state = kCommands;
            return true;
        }
        break;
    }
    case kSuccess:
    case kFailure:
        guides[2].visible = true;
        if (UpdateMessage() != kDialogWaiting) {
            state = kCommands;
        }
        break;
    case kConfirm:
        guides[3].visible = true;
        switch (UpdateConfirmation()) {
        case kDialogYes:
            step = CreateProfile() ? kSuccess : kFailure;
            break;
        case kDialogNo:
        case kDialogCanceled:
            state = kCommands;
            break;
        }
        break;
    }
    return true;
}

template<CProfileMenu::Command action>
__forceinline bool CProfileMenu::UpdateFileOperation() {
    switch (step) {
    case kChoose:
        guides[4].visible = true;
        switch (UpdateProfileList(file_name, display_name)) {
        case kDialogAccepted:
            message = display_name + (action == kCopy ? " をコピーしますか？" : " を削除しますか？");
            ShowConfirmation(message.c_str(), false);
            step = kConfirm;
            break;
        case kDialogCanceled:
            state = kCommands;
            break;
        }
        break;
    case kSuccess:
    case kFailure:
        guides[2].visible = true;
        if (UpdateMessage() != kDialogWaiting) {
            step = kChoose;
        }
        break;
    case kConfirm:
        guides[3].visible = true;
        switch (UpdateConfirmation()) {
        case kDialogYes:
            step = (action == kCopy ? CopyProfile() : DeleteProfile()) ? kSuccess : kFailure;
            break;
        case kDialogNo:
        case kDialogCanceled:
            step = kChoose;
            break;
        }
        break;
    }
    return true;
}

bool CProfileMenu::UpdateCopy() {
    return UpdateFileOperation<kCopy>();
}

bool CProfileMenu::UpdateDelete() {
    return UpdateFileOperation<kDelete>();
}

bool CProfileMenu::UpdateRename() {
    switch (step) {
    case kChoose:
        guides[4].visible = true;
        switch (UpdateProfileList(file_name, display_name)) {
        case kDialogAccepted:
            g_Ime.SetActive(true);
            g_Ime.SetText(display_name.c_str());
            name_box->visible = true;
            step = kEnterName;
            break;
        case kDialogCanceled:
            state = kCommands;
            break;
        }
        break;
    case kEnterName: {
        guides[1].visible = true;
        signed char result = field.Update();
        if (result > 0) {
            PlaySystemSound(kMenuConfirm);
            name_box->visible = false;
            field.Read(new_name);
            if (new_name == "") {
                step = kChoose;
                g_Ime.SetActive(false);
                break;
            }
            new_file = new_name + ".pf";
            if (_stricmp(new_file.c_str(), file_name.c_str()) == 0) {
                step = kChoose;
            } else if (g_ProfileList.Contains(new_file)) {
                message = new_name + " に上書きしますか？";
                ShowConfirmation(message.c_str(), false);
                step = kConfirm;
            } else {
                step = RenameProfile() ? kSuccess : kFailure;
            }
            g_Ime.SetActive(false);
        } else if (result < 0) {
            g_Ime.SetActive(false);
            PlaySystemSound(kMenuCancel);
            name_box->visible = false;
            step = kChoose;
        }
        break;
    }
    case kSuccess:
    case kFailure:
        guides[2].visible = true;
        if (UpdateMessage() != kDialogWaiting) {
            step = kChoose;
        }
        break;
    case kConfirm:
        guides[3].visible = true;
        switch (UpdateConfirmation()) {
        case kDialogYes:
            step = RenameProfile() ? kSuccess : kFailure;
            break;
        case kDialogNo:
        case kDialogCanceled:
            step = kChoose;
            break;
        }
        break;
    }
    return true;
}
