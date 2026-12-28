#include "game/match.h"
#include "game/state.h"
#include "game/network_display.h"
#include "game/scene.h"
#include "battle/match_setup.h"
#include "input/device_assignment.h"
#include "input/profile.h"
#include "io/game_config.h"
#include "replay/replay.h"

void BeginMatch(int mode, int replay_mode) {
    g_MatchSetup.random_stage = true;
    g_MatchSetup.random_track = true;
    g_MatchSetup.players[0].character = 0;
    g_MatchSetup.players[1].character = 15;
    g_MatchSetup.stage = 0;
    g_MatchSetup.random_character[0] = false;
    g_MatchSetup.random_character[1] = false;
    g_MatchSetup.random_deck[0] = false;
    g_MatchSetup.random_deck[1] = false;
    g_MatchSetup.players[0].deck_slot = 0;
    g_MatchSetup.players[1].deck_slot = 0;
    g_MatchSetup.players[0].palette = 0;
    g_MatchSetup.players[1].palette = 0;

    g_GameMode = mode;
    g_ReplayMode = replay_mode;
    ClearDevice(0);
    ClearDevice(1);
    ClaimDevice(0, false);
    g_MatchSetup.difficulty = g_Config.difficulty;

    switch (g_GameMode) {
    case kHostMode:
    case kClientMode:
        g_Network->BindInputs(g_PlayerInputs[0], &g_PlayerProfiles[0]);
        g_Network->replay = &g_Replay;
        g_PlayerInputs[0] = g_Network->players[0].manager;
        g_PlayerInputs[1] = g_Network->players[1].manager;
        break;
    case kSpectatorMode:
        g_Network->BindInputs(g_PlayerInputs[0], &g_PlayerProfiles[0]);
        g_Network->replay = &g_Replay;
        break;
    }
    RequestScene(kCreateBattleManagers);
}
