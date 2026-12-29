#pragma once

#include "input/menu_battle.h"
#include "input/menu_result.h"
#include "../battle/manager_stub.h"
#include "battle/screen_fade.h"
#include "game/network_display.h"
#include "../support/session_fixture.h"
#include "game/state.h"
#include "io/game_config.h"
#include "replay/replay.h"

bool g_UseNetworkNames;
ScreenFade g_ScreenFade;
static unsigned result_saves;
static unsigned restarts;

// Only the continue hook may reach the story manager from these menu tests.
void CBattleManagerStory::Load(MatchSetup*) { assert(false); }
void CBattleManagerStory::Reset() { assert(false); }
int CBattleManagerStory::Update() { assert(false); return 0; }
int CBattleManagerStory::UpdateIntro() { assert(false); return 0; }
int CBattleManagerStory::UpdateRoundStart() { assert(false); return 0; }
int CBattleManagerStory::UpdateFight() { assert(false); return 0; }
int CBattleManagerStory::UpdateRoundEnd() { assert(false); return 0; }
int CBattleManagerStory::UpdateMatchEnd() { assert(false); return 0; }
int CBattleManagerStory::UpdateResults() { assert(false); return 0; }
void CBattleManagerStory::KnockOut(Character*) { assert(false); }
void CBattleManagerStory::ScoreRound() { assert(false); }
void CBattleManagerStory::SetPhase(int) { assert(false); }
void CBattleManagerStory::Draw() { assert(false); }
void CBattleManagerStory::AdvanceFrame() { assert(false); }
void CBattleManagerStory::UpdateInputs() { assert(false); }

class TestStory : public CBattleManagerStory {
public:
    TestStory() {
        outcome = 0;
        remaining_continues = 3;
        continued = false;
    }
};

void CBattleManagerStory::RestartAfterContinue() {
    ++restarts;
}

// Keep the recording-mode check in SaveCurrentReplay, but stop before disk access.
int Replay::MakePath(char* dest, const char* left, const char* right) {
    assert(this == &g_Replay && left && right);
    strcpy_s(dest, MAX_PATH, "sample.rep");
    return 0;
}

void Replay::Save(const char* path) {
    assert(this == &g_Replay && !strcmp(path, "sample.rep"));
    ++result_saves;
}

static void TestContinue() {
    g_MenuController->Clear();
    SetKeyHeld(DIK_ESCAPE, 0);
    g_GameMode = 0;
    SetReplayMode(1);
    TestStory battle;
    for (signed char mode = 0; mode < 4; ++mode) {
        g_Config.replay_save_mode = mode;
        unsigned before = result_saves;
        CMenuContinue menu(&battle);
        assert(menu.state == CMenuContinue::kAskContinue);
        assert(result_saves == before + (mode < 2));
    }

    g_Config.replay_save_mode = 4;
    InputCounters& held = g_MenuController->held;
    CMenuContinue menu(&battle);
    assert(menu.manager == &battle && menu.state == CMenuContinue::kAskSave);
    assert(menu.Update() && g_YesSelected->visible);
    unsigned before = result_saves;
    held.buttons[0] = 1;
    assert(menu.Update() && menu.state == CMenuContinue::kSaved);
    assert(result_saves == before + 1 && g_DialogBox->visible);
    held.buttons[0] = 0;
    held.buttons[1] = 1;
    assert(menu.Update() && menu.state == CMenuContinue::kAskContinue);
    held.buttons[1] = 0;
    assert(menu.Update() && g_YesSelected->visible && dialog_text.find('3') != std::string::npos);
    held.buttons[0] = 1;
    assert(menu.Update() && menu.state == CMenuContinue::kFade);
    assert(battle.continued && battle.remaining_continues == 2);
    held.buttons[0] = 0;
    assert(menu.Update() && menu.state == CMenuContinue::kRestart && IsFadingOut());
    assert(menu.Update() && !restarts && g_ScreenFade.color == 0xff000000);
    FadeOut(0xff000000, 0);
    assert(!menu.Update() && restarts == 1 && g_ScreenFade.speed < 0);

    // A second defeat goes straight to the continue prompt, even in automatic mode.
    g_Config.replay_save_mode = 0;
    CMenuContinue second(&battle);
    assert(second.state == CMenuContinue::kAskContinue && result_saves == before + 1);
    assert(second.Update() && g_YesSelected->visible);
    held.buttons[1] = 1;
    assert(second.Update() && ReplayMode() == 0);
    assert(g_Menus.size() == 1 && battle.remaining_continues == 2);
    CMenuEnd* results = static_cast<CMenuEnd*>(g_Menus.back());
    assert(results->manager == &battle && results->state == CMenuEnd::kResults);
    PopMenu();
    g_MenuController->Clear();
}

static void TestResults() {
    g_GameMode = 3;
    SetReplayMode(1);
    g_Config.replay_save_mode = 4;
    TestStory battle;
    InputCounters& held = g_MenuController->held;
    unsigned before = result_saves;
    {
        CMenuEnd menu(&battle);
        assert(menu.Update() && menu.state == CMenuEnd::kResults && !g_DialogBox->visible);
        SetKeyHeld(DIK_ESCAPE, 1);
        assert(menu.Update() && menu.state == CMenuEnd::kAskSave && last_cue == kMenuConfirm);
        SetKeyHeld(DIK_ESCAPE, 0);
        assert(menu.Update() && g_NoSelected->visible);
        held.buttons[0] = 1;
        assert(menu.Update() && battle.outcome == 1 && result_saves == before);
        assert(menu.Update() && !g_DialogBox->visible);
        g_MenuController->Clear();
    }
    battle.outcome = 0;
    // Practice discards uncredited rewards and skips the result screen.
    SessionFixture names;
    g_Network = &names;
    g_GameMode = 7;
    g_GameProgress.rewards.insert(1);
    int saves = progress_saves;
    {
        CMenuEnd menu(&battle);
        assert(g_UseNetworkNames && g_GameProgress.rewards.empty() && !g_RewardCount);
        assert(progress_saves == saves && menu.state == CMenuEnd::kAskSave);
        assert(menu.Update() && g_NoSelected->visible);
        held.horizontal = -1;
        assert(menu.Update() && g_YesSelected->visible);
        held.horizontal = 0;
        held.buttons[0] = 1;
        assert(menu.Update() && menu.state == CMenuEnd::kSaved && result_saves == before + 1);
        assert(!battle.outcome);
        held.buttons[0] = 0;
        held.buttons[1] = 1;
        assert(menu.Update() && battle.outcome == 2);
        g_MenuController->Clear();
    }
    g_Network = NULL;
    assert(!g_UseNetworkNames);
    g_GameMode = 3;
    g_Config.replay_save_mode = 1;
    {
        CMenuEnd menu(NULL);
        held.buttons[1] = 1;
        assert(menu.Update() && g_RequestedMenu == 2 && result_saves == before + 2);
        g_MenuController->Clear();
    }
    SetReplayMode(2);
    {
        CMenuEnd menu(NULL);
        held.buttons[0] = 1;
        assert(menu.Update() && g_RequestedMenu == 2 && result_saves == before + 2);
        g_MenuController->Clear();
    }
}

static void TestBattleMenu() {
    TestStory battle;
    SetReplayMode(1);
    g_Config.replay_save_mode = 4;
    InputCounters& held = g_MenuController->held;
    for (int mode = 0; mode <= 2; ++mode) {
        g_GameMode = mode;
        CMenuBattle story(&battle);
        assert(story.cursor.count == 4 && story.commands[2] == CMenuBattle::kSelect);
        assert(story.commands[3] == CMenuBattle::kTitle);
        held.buttons[0] = 1;
        assert(!story.Update() && last_cue == kMenuConfirm);
        held.buttons[0] = 0;
    }
    g_GameMode = 7;
    {
        CMenuBattle practice(&battle);
        assert(practice.cursor.count == 3 && practice.commands[2] == CMenuBattle::kTitle);
        SetKeyHeld(DIK_ESCAPE, 1);
        assert(!practice.Update() && last_cue == kMenuCancel);
        SetKeyHeld(DIK_ESCAPE, 0);
    }
    g_GameMode = 3;
    CMenuBattle menu(&battle);
    assert(menu.commands.size() == 5 && menu.cursor.count == 5);
    assert(menu.cursor.index == 0 && menu.cursor.axis == &held.vertical);
    for (int player = 0; player < 2; ++player) {
        held.vertical = 1;
        assert(menu.Update() && last_cue == kMenuMove);
        held.vertical = 0;
        held.buttons[0] = 1;
        assert(menu.Update() && g_Menus.size() == 1);
        CProfileKeyConfig* keys = static_cast<CProfileKeyConfig*>(g_Menus.back());
        assert(keys->player == player && keys->profile == Profile(player));
        PopMenu();
        held.buttons[0] = 0;
    }

    // Cancel keeps the pause menu open. Choosing No exits without saving.
    unsigned before = result_saves;
    held.vertical = 1;
    held.buttons[0] = 1;
    assert(menu.Update() && menu.state == CMenuBattle::kAskSelect && g_NoSelected->visible);
    g_MenuController->Clear();
    held.buttons[1] = 1;
    assert(menu.Update() && menu.state == CMenuBattle::kCommands && !battle.outcome);
    held.buttons[1] = 0;
    held.buttons[0] = 1;
    assert(menu.Update() && menu.state == CMenuBattle::kAskSelect);
    assert(menu.Update() && battle.outcome == 1 && result_saves == before);
    assert(menu.Update() && !g_DialogBox->visible);

    battle.outcome = 0;
    held.vertical = 1;
    assert(menu.Update() && menu.state == CMenuBattle::kAskTitle);
    g_MenuController->Clear();
    held.horizontal = -1;
    assert(menu.Update() && g_YesSelected->visible);
    held.horizontal = 0;
    held.buttons[0] = 1;
    assert(menu.Update() && menu.state == CMenuBattle::kSavedTitle);
    assert(result_saves == before + 1 && !battle.outcome);
    held.buttons[0] = 0;
    assert(menu.Update() && !battle.outcome);
    held.buttons[1] = 1;
    assert(menu.Update() && battle.outcome == 2);
    g_MenuController->Clear();

    // Only setting 4 asks here. The result and continue menus ask for any other mode.
    for (signed char mode = 0; mode <= 5; ++mode) {
        if (mode == 4) {
            continue;
        }
        before = result_saves;
        battle.outcome = 0;
        g_Config.replay_save_mode = mode;
        CMenuBattle leaving(&battle);
        leaving.cursor.index = CMenuBattle::kSelect;
        held.buttons[0] = 1;
        assert(leaving.Update() && battle.outcome == 1 && result_saves == before + (mode < 2));
        g_MenuController->Clear();
    }
}
