#include "input/select_roster.h"

const SelectRoster g_SelectRoster = {
    // The character strip ends with Random.
    {
        kSuika, kYukari, kYuyuko, kRemilia, kYoumu, kPatchouli, kAlice, kSakuya, kMarisa,
        kReimu, kSanae, kChirno, kMeirin, kUtsuho, kSuwako, kUdonge, kAya, kKomachi, kIku,
        kTenshi, kPlayableCharacters
    },
    {
        kPatchouli, kAlice, kMarisa, kReimu, kSanae, kChirno, kMeirin, kUtsuho, kSuwako,
        kPlayableCharacters
    },
    0,

    // Stage and track IDs begin with Random (99). A stage without an alternate uses -1.
    { 99, 0, 1, 2, 3, 4, 5, 10, 11, 12, 13, 14, 15, 16, 17, 18, 30, 31, 32, 33, 34 },
    0,
    { 99, 0, 1, 2, 3, 4, 5, 40, 41, 12, 42, 43, 14, 17, 16, 20, 31, 30, 32, 33, 35 },
    0,
    { -1, 19, 18, 22, 21, -1, -1, 10, 11, -1, 13, 15, -1, -1, -1, -1, -1, 34, -1, -1, -1 },

    // Standalone edition.
    { 99, 10, 11, 13, 14, 30, 31, 32, 33, 34 },
    { 99, 40, 41, 42, 43, 31, 30, 32, 33, 35 },
    { -1, -1, -1, -1, -1, -1, 34, -1, -1, -1 }
};
