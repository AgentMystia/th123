#include "game/match.h"
#include "battle/match_setup.h"
#include "core/random.h"
#include "input/controls.h"
#include "input/profile.h"

void PrepareStoryMatch(int) {
    PlayerInfo& player = g_MatchSetup.players[0];
    PlayerInfo& opponent = g_MatchSetup.players[1];
    player.player_index = 0;
    opponent.player_index = 1;
    player.control_mode = 1;
    opponent.control_mode = 2;
    player.palette = 0;
    opponent.palette = 0;
    g_PlayerProfiles[0].GetDeck(&player.deck, player.character, player.deck_slot);
    g_PlayerProfiles[0].SelectDevice(g_PlayerDevices[0]);
    player.controller = &g_PlayerProfiles[0].controller;
    opponent.controller = 0;
    g_MatchSetup.seed = RandomU32();
    g_MatchSetup.stage = 0;
    g_MatchSetup.music = 0;
}
