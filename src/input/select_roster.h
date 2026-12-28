#pragma once

#include "layout.h"
#include "core/character_id.h"

// The three index tables for each version share their order with its stage list.
// The full tables have one 32-bit alignment slot between adjacent arrays.
struct SelectRoster {
    enum { kFullCount = 21, kStandaloneCount = 10 };

    CharacterId full_characters[kFullCount];
    CharacterId standalone_characters[kStandaloneCount];
    int padding_07c;
    int full_stages[kFullCount];
    int padding_0d4;
    int full_tracks[kFullCount];
    int padding_12c;
    int full_alternates[kFullCount];
    int standalone_stages[kStandaloneCount];
    int standalone_tracks[kStandaloneCount];
    int standalone_alternates[kStandaloneCount];
};

TH123_SIZE(SelectRoster, 0x1fc);
TH123_OFFSET(SelectRoster, standalone_characters, 0x54);
TH123_OFFSET(SelectRoster, full_stages, 0x80);
TH123_OFFSET(SelectRoster, full_tracks, 0xd8);
TH123_OFFSET(SelectRoster, full_alternates, 0x130);
TH123_OFFSET(SelectRoster, standalone_stages, 0x184);
TH123_OFFSET(SelectRoster, standalone_tracks, 0x1ac);
TH123_OFFSET(SelectRoster, standalone_alternates, 0x1d4);

extern const SelectRoster g_SelectRoster;
