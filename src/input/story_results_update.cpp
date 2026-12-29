#include "input/story_results.h"
#include "input/profile_menu.h"
#include "input/controls.h"
#include "input/direct_input.h"
#include "battle/match_setup.h"
#include "game/match.h"
#include "game/mode.h"
#include "core/sound.h"

bool CMenuResult::Update() {
    if (!results[character].Count()) {
        return false;
    }
    return UpdateCards();
}

bool CMenuResult::UpdateCards() {
    guide.Update();
    const InputCounters& held = g_MenuController->held;
    if (character_cursor.Update()) {
        PlaySystemSound(kMenuMove);
        character = characters[character_cursor.index];
        Refresh();
    } else if (card_cursor.Update()) {
        PlaySystemSound(kMenuMove);
    }
    if (held.buttons[0] == 1) {
        if (results[character].cards[card_cursor.index] >= 0) {
            PlaySystemSound(kMenuConfirm);
            BeginMatch(kScenarioMode, kReplayRecord);
            GetMatchSetup()->players[0].character = character;
            GetMatchSetup()->difficulty = results[character].difficulties[card_cursor.index];
            GetMatchSetup()->players[1].character = results[character].opponents[card_cursor.index];
            GetMatchSetup()->players[1].deck.clear();
            GetMatchSetup()->players[1].deck.push_back(results[character].cards[card_cursor.index]);
            PrepareStoryMatch(0);
            g_RequestedMenu = 6;
            g_ActiveMenu = 7;
        }
    } else if (held.buttons[2] == 1) {
        PlaySystemSound(kMenuConfirm);
        OpenMenu(new CProfileMenu);
    } else if (held.buttons[1] == 1 || KeyPressed(DIK_ESCAPE)) {
        PlaySystemSound(kMenuCancel);
        return false;
    }
    return true;
}
