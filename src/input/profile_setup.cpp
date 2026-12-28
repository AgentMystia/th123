#include "input/profile.h"
#include "input/direct_input.h"
#include "io/system.h"

PlayerProfile::PlayerProfile() {
    name_texture = 0;
    controller.manager = &input;
}

void PlayerProfile::ReleaseNameTexture() {
    if (name_texture) {
        g_TextureManager.Release(name_texture);
        name_texture = 0;
    }
}

void PlayerProfile::SelectDevice(signed char device) {
    selected_device = device;
    if (device == kKeyboardDevice) {
        input.SetBindings(keyboard);
    } else {
        gamepad.device = device;
        input.SetBindings(gamepad);
    }
}

CardDeck* PlayerProfile::GetDeck(CardDeck* destination, int character, signed char slot) {
    if (destination) {
        *destination = decks[character][slot];
    }
    return &decks[character][slot];
}

void PlayerProfile::UpdateDisplayName() {
    display_name = file_name;
    display_name.erase(file_name.size() - 3, 3);
    // Finish the character crossing byte 24, even if it ends at byte 25.
    size_t offset = 0;
    while (offset < display_name.size()) {
        offset += 1 + g_System.IsSjisLeadByte(file_name[offset]);
        if (offset >= 24) {
            display_name.erase(offset, display_name.size() - offset);
        }
    }
}

void PlayerProfile::ResetDefaults() {
    file_name = "";
    display_name = "";

    // The eighth action retains the zero binding on both devices.
    memset(&keyboard, 0, sizeof(keyboard));
    keyboard.device = kKeyboardDevice;
    keyboard.keys[kBindUp] = DIK_UP;
    keyboard.keys[kBindDown] = DIK_DOWN;
    keyboard.keys[kBindLeft] = DIK_LEFT;
    keyboard.keys[kBindRight] = DIK_RIGHT;
    keyboard.keys[kFirstButtonBinding + 0] = DIK_Z;
    keyboard.keys[kFirstButtonBinding + 1] = DIK_X;
    keyboard.keys[kFirstButtonBinding + 2] = DIK_C;
    keyboard.keys[kFirstButtonBinding + 3] = DIK_A;
    keyboard.keys[kFirstButtonBinding + 4] = DIK_S;
    keyboard.keys[kFirstButtonBinding + 5] = DIK_D;
    keyboard.keys[kFirstButtonBinding + 6] = DIK_Q;

    memset(&gamepad, 0, sizeof(gamepad));
    gamepad.device = 0;
    gamepad.keys[kFirstButtonBinding + 0] = 0;
    gamepad.keys[kFirstButtonBinding + 1] = 1;
    gamepad.keys[kFirstButtonBinding + 2] = 2;
    gamepad.keys[kFirstButtonBinding + 3] = 3;
    gamepad.keys[kFirstButtonBinding + 4] = 4;
    gamepad.keys[kFirstButtonBinding + 5] = 5;
    gamepad.keys[kFirstButtonBinding + 6] = 6;
    controller.control_option = 0;
    selected_device = kKeyboardDevice;

    for (int character = 0; character < kCharacters; ++character) {
        for (int slot = 0; slot < kDeckSlots; ++slot) {
            decks[character][slot].clear();
        }
    }
    for (int character = 0; character < kCharacters; ++character) {
        for (int slot = 0; slot < kDeckSlots; ++slot) {
            LoadDefaultDeck(&decks[character][slot], character);
        }
    }
}

PlayerProfile* Profile(int player) {
    return &g_PlayerProfiles[player];
}
