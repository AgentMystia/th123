#pragma once

#include "battle/match_setup.h"
#include "game/match.h"
#include "input/story_results.h"

static bool testing_title;
static int title_mode;
static int title_replay_mode;
static int scenario_begins;
static int scenarios;

void BeginMatch(int mode, int replay_mode) {
    if (testing_title) {
        title_mode = mode;
        title_replay_mode = replay_mode;
        return;
    }
    assert(mode == kScenarioMode && replay_mode == 1);
    assert(scenario_begins == scenarios);
    ++scenario_begins;
}

static int story_starts;
static bool testing_selection;

void PrepareStoryMatch(int argument) {
    if (testing_selection) {
        assert(!argument);
        ++story_starts;
        return;
    }
    assert(!argument && scenario_begins == scenarios + 1);
    assert(g_MatchSetup.players[1].deck.size() == 1);
    ++scenarios;
}

static void TestStoryResults() {
    g_MenuController->Clear();
    InputCounters& held = g_MenuController->held;
    GameProgress& progress = *GetGameProgress();
    progress.story_enabled[kChirno] = false;
    progress.story_enabled[kMeirin] = false;
    {
        CMenuResult empty;
        assert(empty.character == kSanae && empty.character_count == 1);
        assert(empty.loaded[kSanae] && !empty.Update());
    }
    progress.story_enabled[kChirno] = true;
    progress.story_enabled[kMeirin] = true;
    StoryCardStats hidden = { kReimu, 0, 110, 0, 0, 0 };
    StoryCardStats played = { kReimu, 2, 111, 12, 7, 119 };
    StoryCardStats missing = { kMarisa, 1, 999, 5, 0, 0 };
    StoryCardStats final = { kMarisa, 3, 112, 8, 4, 60 };
    GameProgress::StoryCards& cards = progress.story_cards[kSanae];
    cards.push_back(hidden);
    for (int i = 0; i < 15; ++i) {
        cards.push_back(played);
    }
    cards.push_back(missing);
    cards.push_back(final);
    progress.story_cards[kChirno].push_back(played);
    progress.story_cards[kMeirin].push_back(final);
    unsigned first_page, second_page, portrait;
    {
        CMenuResult menu;
        ResultList& list = menu.results[kSanae];
        assert(menu.character_count == 3 && menu.character == kSanae);
        assert(menu.anchor->visible && list.Count() == 17 && story_reads == 2);
        assert(list.names == list.labels && list.cards[0] == -1 && list.cards[16] == 112);
        assert(list.names[0].find("<color 808080>") == 0);
        assert(list.names[1].find("H  007/012  Time 01.98") != std::string::npos);
        assert(list.names[16].find("L  004/008  Time 01.00") != std::string::npos);
        assert(list.opponents[16] == kMarisa && list.difficulties[16] == 3);
        first_page = list.textures[0];
        second_page = list.textures[1];
        portrait = menu.portrait_texture;
        assert(menu.portrait.vertices[0].color == 0xff808080);
        assert(menu.card_cursor.visible == 16 && menu.card_cursor.count == 17);

        // A concealed card takes precedence over cancel but cannot start a match.
        held.buttons[0] = held.buttons[1] = 1;
        assert(menu.Update() && !scenarios && !scenario_begins);
        g_MenuController->Clear();
        held.vertical = -1;
        assert(menu.Update() && menu.card_cursor.index == 16 && menu.card_cursor.first == 1);
        assert(last_cue == kMenuMove);
        AttachDevice();
        menu.design.cursor = menu.design.objects.end();
        g_Log.draw_count = 0;
        drawing_results = &list;
        menu.Draw();
        drawing_results = NULL;
        assert(result_rows == 16 && DrawsForTexture(portrait) == 1);
        assert(FindDraw(portrait).vertices[0].x == -64.5f);

        // Switching characters replaces the portrait and retains earlier label pages.
        held.horizontal = 1;
        assert(menu.Update() && menu.character == kChirno && story_reads == 3);
        assert(!textures[portrait].live && textures[first_page].live);
        assert(menu.card_cursor.index == 0 && menu.card_cursor.count == 1);
        held.vertical = 0;
        assert(menu.Update() && menu.character == kMeirin && story_reads == 4);
        assert(menu.Update() && menu.character == kSanae && story_reads == 4);
        assert(list.textures[0] == first_page && list.textures[1] == second_page);
        portrait = menu.portrait_texture;
        held.horizontal = 0;
        held.buttons[2] = 1;
        assert(menu.Update() && last_cue == kMenuConfirm && g_Menus.size() == 1);
        PopMenu();
        g_MenuController->Clear();
        held.vertical = -1;
        held.buttons[0] = 1;
        g_MatchSetup.players[1].deck.push_back(123);
        assert(menu.Update() && last_cue == kMenuConfirm && scenarios == 1);
        assert(g_MatchSetup.players[0].character == kSanae && g_MatchSetup.difficulty == 3);
        assert(g_MatchSetup.players[1].character == kMarisa);
        assert(g_MatchSetup.players[1].deck.front() == 112);
        assert(g_RequestedMenu == 6 && g_ActiveMenu == 7);
        menu.OnResume();
        assert(g_RequestedMenu == kNoMenu);
        g_MenuController->Clear();
        SetKeyHeld(DIK_ESCAPE, 1);
        assert(!menu.Update() && last_cue == kMenuCancel);
        SetKeyHeld(DIK_ESCAPE, 0);
    }
    assert(!textures[first_page].live && !textures[second_page].live && !textures[portrait].live);
    cards.clear();
    progress.story_cards[kChirno].clear();
    progress.story_cards[kMeirin].clear();
}
