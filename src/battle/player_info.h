#pragma once

#include "core/card_deck.h"

struct BattleController;

// Match setup copies the selected profile deck into this record. The controller
// stays with the profile. Without one, the character follows control_mode.
struct PlayerInfo {
    int character;
    char player_index;
    char palette;
    char control_mode;
    signed char deck_slot;
    CardDeck deck;
    BattleController* controller;
};

TH123_SIZE(PlayerInfo, 0x20);
TH123_OFFSET(PlayerInfo, deck, 0x08);
TH123_OFFSET(PlayerInfo, controller, 0x1c);
