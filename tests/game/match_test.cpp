#include "game/match.h"
#include "../support/session_fixture.h"
#include "game/scene.h"
#include "game/state.h"
#include "battle/match_setup.h"
#include "core/random.h"
#include "core/character_id.h"
#include "input/controls.h"
#include "input/profile.h"
#include "io/game_config.h"
#include "replay/replay.h"
#include "network_display_checks.h"

#include <assert.h>

static int requests;

bool RequestScene(int task) {
    assert(task == kCreateBattleManagers);
    ++requests;
    return true;
}

static int defaults;

CardDeck* PlayerProfile::LoadDefaultDeck(CardDeck* deck, int character) {
    assert(this == &g_PlayerProfiles[1] && character == kSanae);
    assert(deck == &g_MatchSetup.players[1].deck);
    ++defaults;
    deck->assign(1, 104);
    return deck;
}

static void CheckSelection() {
    g_Config.difficulty = 3;
    g_MatchSetup.music = 12;
    g_MatchSetup.stage = 9;
    g_MatchSetup.seed = 0x11223344;
    g_Gamepads.resize(2);
    for (signed char device = kNoDevice; device < 2; ++device) {
        g_MenuInput.active_device = device;
        g_PlayerInputs[1] = &g_Gamepads[1];
        g_PlayerDevices[1] = 1;
        g_MatchSetup.players[0].deck_slot = 3;
        g_MatchSetup.players[1].palette = 5;
        g_MatchSetup.random_stage = g_MatchSetup.random_track = false;
        for (int i = 0; i < 2; ++i) {
            g_MatchSetup.random_character[i] = true;
            g_MatchSetup.random_deck[i] = true;
        }
        BeginMatch(kArcadeMode, 2);
        assert(g_MatchSetup.random_stage && g_MatchSetup.random_track);
        for (int i = 0; i < 2; ++i)
            assert(!g_MatchSetup.random_character[i] && !g_MatchSetup.random_deck[i]);
        assert(GameMode() == kArcadeMode && ReplayMode() == 2);
        assert(g_MatchSetup.players[0].character == 0 && g_MatchSetup.players[1].character == 15);
        assert(g_MatchSetup.players[0].deck_slot == 0 && g_MatchSetup.players[1].palette == 0);
        assert(g_MatchSetup.difficulty == 3 && g_MatchSetup.stage == 0);
        assert(g_MatchSetup.music == 12 && g_MatchSetup.seed == 0x11223344);
        assert(g_PlayerDevices[0] == device);
        assert(g_PlayerInputs[0] == (device < 0 ? &g_KeyboardInput : &g_Gamepads[device]));
        assert(!g_PlayerInputs[1] && g_PlayerDevices[1] == kNoDevice);
    }
    assert(requests == 4 && bindings == 0);
}

static void CheckStory() {
    SeedRandom(5489);
    g_MenuInput.active_device = kKeyboardDevice;
    BeginMatch(kStoryMode, 1);
    PlayerProfile& profile = g_PlayerProfiles[0];
    profile.keyboard.device = kKeyboardDevice;
    profile.decks[3][2].push_back(203);
    PlayerInfo& player = g_MatchSetup.players[0];
    player.character = 3;
    player.deck_slot = 2;
    PrepareStoryMatch();
    const PlayerInfo& opponent = g_MatchSetup.players[1];
    assert(player.controller == &profile.controller && !opponent.controller);
    assert(player.player_index == 0 && opponent.player_index == 1);
    assert(player.control_mode == 1 && opponent.control_mode == 2);
    assert(player.palette == 0 && opponent.palette == 0);
    assert(player.deck == profile.decks[3][2]);
    profile.decks[3][2].clear();
    assert(player.deck.size() == 1 && player.deck.front() == 203);
    assert(g_MatchSetup.seed == 3499211612U);
    assert(g_MatchSetup.stage == 0 && g_MatchSetup.music == 0);
    assert(profile.selected_device == kKeyboardDevice);
}

static void CheckDecksAndDevices() {
    PlayerInfo& left = g_MatchSetup.players[0];
    PlayerInfo& right = g_MatchSetup.players[1];
    PlayerProfile& first = g_PlayerProfiles[0];
    PlayerProfile& second = g_PlayerProfiles[1];
    first.keyboard.device = second.keyboard.device = kKeyboardDevice;
    g_PlayerDevices[0] = kKeyboardDevice;
    g_PlayerDevices[1] = kNoDevice;
    left.character = kAlice;
    right.character = kSanae;
    left.deck_slot = 3;
    right.deck_slot = 1;
    first.decks[kAlice][3].push_back(101);
    first.decks[kSanae][1].push_back(102);
    second.decks[kSanae][1].push_back(103);
    right.deck.assign(1, 42);
    g_Config.difficulty = 2;
    g_MatchSetup.difficulty = 0;

    g_GameMode = kArcadeMode;
    PrepareVersusMatch();
    assert(g_MatchSetup.difficulty == 2);
    assert(left.player_index == 0 && right.player_index == 1);
    assert(left.control_mode == 1 && right.control_mode == 1);
    assert(left.deck == first.decks[kAlice][3]);
    assert(right.deck.size() == 1 && right.deck.front() == 42);
    assert(left.controller == &first.controller && !right.controller);

    g_GameMode = kVersusCpuMode;
    PrepareVersusMatch();
    assert(defaults == 1 && !right.controller);
    assert(right.deck.size() == 1 && right.deck.front() == 104);

    g_GameMode = kVersusPlayerMode;
    PrepareVersusMatch();
    assert(right.deck == second.decks[kSanae][1]);
    assert(right.controller == &second.controller);
    assert(second.selected_device == kKeyboardDevice);
    g_PlayerDevices[1] = 1;
    PrepareVersusMatch();
    assert(second.selected_device == 1);
    g_PlayerDevices[0] = 0;
    g_PlayerDevices[1] = kNoDevice;
    PrepareVersusMatch();
    assert(first.selected_device == 0 && second.selected_device == kNoDevice);

    g_GameMode = kPracticeMode;
    PrepareVersusMatch();
    assert(!right.controller && right.control_mode == 3);
    assert(right.deck == first.decks[kSanae][1]);
    assert(defaults == 1);
}

static void CheckStageSelection() {
    // Practice uses the same profile for both decks. Put the exemption on
    // only one side, beyond the first deque block.
    g_GameMode = kPracticeMode;
    PlayerInfo& left = g_MatchSetup.players[0];
    PlayerInfo& right = g_MatchSetup.players[1];
    left.character = right.character = kRemilia;
    left.deck_slot = 0;
    right.deck_slot = 1;
    CardDeck& first = g_PlayerProfiles[0].decks[kRemilia][0];
    CardDeck& second = g_PlayerProfiles[0].decks[kRemilia][1];
    first.assign(19, 41);
    first.push_back(6);

    const unsigned seeds[] = {5489, 0, 1};
    const int allowed[] = {14, 16, 34};
    for (int i = 0; i < 3; ++i) {
        SeedRandom(seeds[i]);
        g_MatchSetup.stage = 3;
        PrepareVersusMatch();
        assert(g_MatchSetup.stage == allowed[i]);

        // Keeping an allowed stage consumes only the match seed.
        SeedRandom(5489);
        PrepareVersusMatch();
        assert(g_MatchSetup.seed == 3499211612U);
        assert(g_MatchSetup.stage == allowed[i] && RandomU32() == 581869302U);
    }

    second.push_back(6);
    g_MatchSetup.stage = 3;
    SeedRandom(5489);
    PrepareVersusMatch();
    assert(g_MatchSetup.stage == 3 && RandomU32() == 581869302U);
    first.clear();
    SeedRandom(5489);
    PrepareVersusMatch();
    assert(g_MatchSetup.stage == 14 && RandomU32() == 3890346734U);
}

static void CheckOtherControllers() {
    MatchSession session;
    g_Network = &session;
    g_MenuInput.active_device = kKeyboardDevice;
    for (int mode = kHostMode; mode <= kSpectatorMode; ++mode) {
        // Include the inline string boundary and a full length encoded name.
        if (mode == kHostMode) {
            session.Prepare("0123456789abcdef", 14, "0123456789abcdefg", 13);
        } else if (mode == kClientMode) {
            session.Prepare("0123456789abcdefg", 14, "short", 14);
        } else {
            session.Prepare("0123456789abcdef0123456789abcde", 7,
                            "0123456789abcdef0123456789abcd", 7);
        }
        session.replay = 0;
        BeginMatch(mode, 1);
        assert(session.replay == &g_Replay);
        session.CheckNames();
        if (mode == kSpectatorMode) {
            assert(g_PlayerInputs[0] == &g_KeyboardInput && !g_PlayerInputs[1]);
        } else {
            const int local = mode == kHostMode ? 0 : 1;
            session.local_player = &session.players[local];
            session.selected_input = 0;
            PrepareVersusMatch();
            assert(session.selected_input == &session.inputs[local].manager);
            for (int i = 0; i < 2; ++i) {
                assert(g_MatchSetup.players[i].controller == &session.players[i]);
            }
            assert(g_PlayerInputs[0] == &session.inputs[0].manager);
            assert(g_PlayerInputs[1] == &session.inputs[1].manager);
        }
    }
    assert(bindings == 3 && requests == 8);
    g_Network = 0;
}

int main() {
    CheckSelection();
    CheckStory();
    CheckDecksAndDevices();
    CheckStageSelection();
    CheckOtherControllers();
    return 0;
}
