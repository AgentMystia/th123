#include "input/menu_connect.h"
#include "input/profile.h"
#include "io/profiles.h"

bool CMenuConnect::UpdateProfiles() {
    std::string file_name;
    std::string display_name;
    switch (UpdateProfileList(file_name, display_name)) {
    case kDialogAccepted:
        if (!Profile(0)->Load(file_name.c_str())) {
            break;
        }
        Profile(0)->CreateNameTexture(160, 160, 255);
        SavePlayerSelection();
        state = kCommands;
        break;
    case kDialogCanceled:
        state = kCommands;
        break;
    }
    return true;
}
