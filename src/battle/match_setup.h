#pragma once

#include "battle/player_info.h"

// Shared by character selection, the battle and each recorded replay round.
struct MatchSetup {
    int difficulty;
    signed char stage;
    signed char music;
    PlayerInfo players[2];
    unsigned int seed;
    bool random_character[2];
    bool random_deck[2];
    bool random_stage;
    bool random_track;
};

TH123_SIZE(MatchSetup, 0x54);
TH123_OFFSET(MatchSetup, players, 0x08);
TH123_OFFSET(MatchSetup, seed, 0x48);
TH123_OFFSET(MatchSetup, random_character, 0x4c);
TH123_OFFSET(MatchSetup, random_deck, 0x4e);
TH123_OFFSET(MatchSetup, random_stage, 0x50);
TH123_OFFSET(MatchSetup, random_track, 0x51);

extern MatchSetup g_MatchSetup;
MatchSetup* GetMatchSetup();
