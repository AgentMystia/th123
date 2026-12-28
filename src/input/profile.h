#pragma once

#include "core/card_deck.h"
#include "input/input_manager.h"
#include "graphics/sprite.h"
#include <string>

struct PlayerProfile {
    enum { kCharacters = 20, kDeckSlots = 4 };

    PlayerProfile();
    void ReleaseNameTexture();
    void CreateNameTexture(unsigned char red, unsigned char green, unsigned char blue);
    void SelectDevice(signed char device);
    void UpdateDisplayName();
    void ResetDefaults();
    bool Save(const char* name = 0);
    bool Load(const char* name);
    bool Reload();
    CardDeck* LoadDefaultDeck(CardDeck* destination, int character);
    // Returns the stored deck and optionally copies it into the supplied destination.
    CardDeck* GetDeck(CardDeck* destination, int character, signed char slot);

    TextureHandle name_texture;
    CSprite name_sprite;
    std::string file_name;
    std::string display_name;
    CInputManagerEx input;
    BattleController controller;
    InputBindings keyboard;
    InputBindings gamepad;
    signed char selected_device;
    CardDeck decks[kCharacters][kDeckSlots];
};

TH123_SIZE(PlayerProfile, 0x7ec);
TH123_OFFSET(PlayerProfile, name_sprite, 0x04);
TH123_OFFSET(PlayerProfile, file_name, 0x98);
TH123_OFFSET(PlayerProfile, display_name, 0xb4);
TH123_OFFSET(PlayerProfile, input, 0xd0);
TH123_OFFSET(PlayerProfile, controller, 0x138);
TH123_OFFSET(PlayerProfile, keyboard, 0x140);
TH123_OFFSET(PlayerProfile, gamepad, 0x174);
TH123_OFFSET(PlayerProfile, selected_device, 0x1a8);
TH123_OFFSET(PlayerProfile, decks, 0x1ac);

extern PlayerProfile g_PlayerProfiles[2];
PlayerProfile* Profile(int player);
