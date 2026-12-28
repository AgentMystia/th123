#include "game/match.h"
#include "battle/match_setup.h"
#include "core/character_id.h"
#include "core/random.h"
#include "game/network_display.h"
#include "game/state.h"
#include "input/controls.h"
#include "input/profile.h"
#include "io/game_config.h"

static __forceinline void AssignFirstController() {
    g_PlayerProfiles[0].SelectDevice(g_PlayerDevices[0]);
    g_MatchSetup.players[0].controller = &g_PlayerProfiles[0].controller;
    g_MatchSetup.players[1].controller = 0;
}

void PrepareVersusMatch(int) {
    PlayerInfo& left = g_MatchSetup.players[0];
    PlayerInfo& right = g_MatchSetup.players[1];
    PlayerProfile& first = g_PlayerProfiles[0];
    PlayerProfile& second = g_PlayerProfiles[1];

    left.player_index = 0;
    right.player_index = 1;
    left.control_mode = 1;
    right.control_mode = g_GameMode == kPracticeMode ? 3 : 1;
    switch (g_GameMode) {
    case kVersusCpuMode:
        first.GetDeck(&left.deck, left.character, left.deck_slot);
        second.LoadDefaultDeck(&right.deck, right.character);
        AssignFirstController();
        break;

    case kPracticeMode:
        first.GetDeck(&left.deck, left.character, left.deck_slot);
        first.GetDeck(&right.deck, right.character, right.deck_slot);
        AssignFirstController();
        break;

    case kArcadeMode:
        first.GetDeck(&left.deck, left.character, left.deck_slot);
        AssignFirstController();
        break;

    case kHostMode:
        first.GetDeck(&left.deck, left.character, left.deck_slot);
        first.SelectDevice(g_PlayerDevices[0]);
        g_Network->selected_input = g_Network->local_player->manager;
        left.controller = &g_Network->players[0];
        right.controller = &g_Network->players[1];
        break;

    case kClientMode:
        first.SelectDevice(g_PlayerDevices[0]);
        g_Network->selected_input = g_Network->local_player->manager;
        left.controller = &g_Network->players[0];
        right.controller = &g_Network->players[1];
        break;

    case kVersusPlayerMode:
        first.GetDeck(&left.deck, left.character, left.deck_slot);
        second.GetDeck(&right.deck, right.character, right.deck_slot);
        first.SelectDevice(g_PlayerDevices[0]);
        left.controller = &first.controller;
        // A lone keyboard provides the bindings for both players.
        if (g_PlayerDevices[0] == kKeyboardDevice && g_PlayerDevices[1] == kNoDevice)
            second.SelectDevice(kKeyboardDevice);
        else
            second.SelectDevice(g_PlayerDevices[1]);
        right.controller = &second.controller;
        break;
    }

    g_MatchSetup.seed = RandomU32();
    g_MatchSetup.difficulty = g_Config.difficulty;

    // Card 6 lifts the stage restriction for its owner only.
    const short kStageOverride = 6;
    bool needs_change[2];
    for (int i = 0; i < 2; ++i) {
        PlayerInfo& player = g_MatchSetup.players[i];
        if (player.character == kRemilia) {
            needs_change[i] = true;
            for (CardDeck::iterator it = player.deck.begin(); it != player.deck.end(); ++it) {
                if (*it == kStageOverride) {
                    needs_change[i] = false;
                    break;
                }
            }
        } else {
            needs_change[i] = false;
        }
    }
    if ((needs_change[0] || needs_change[1]) && g_MatchSetup.stage != 14 &&
        g_MatchSetup.stage != 16 && g_MatchSetup.stage != 34) {
        switch (RandomRange(3)) {
        case 0: g_MatchSetup.stage = 14; break;
        case 1: g_MatchSetup.stage = 16; break;
        case 2: g_MatchSetup.stage = 34; break;
        }
    }
}
