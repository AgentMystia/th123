#include "battle/battle_manager.h"
#include "background/manager.h"
#include "battle/character.h"
#include "battle/effect_manager.h"
#include "battle/info_manager.h"
#include "battle/practice.h"
#include "game/character_manager.h"
#include "game/match.h"
#include "game/mode.h"

void CBattleManagerBase::AdvanceFrame() {
    if (players[0]->background_time || players[1]->background_time)
        g_BackgroundManager->visibility_delta = -10;
    if (GameMode() != kHostMode && GameMode() != kClientMode)
        g_PracticeSettings->Update();
    g_EffectManager->Update();
    g_BackgroundManager->Update();
    ++g_BattleFrame;
}

void CBattleManagerBase::UpdateCharacters() {
    g_CharacterManager->Update();
}

void CBattleManagerBase::AdvanceCharacters() {
    g_CharacterManager->AdvanceFrame();
}

void CBattleManagerBase::FinishFrame() {
    AdvanceFrame();
    fight_ready = 0;
    g_InfoManager->Update();
    g_Camera.Track();
    g_Camera.Update();
}

// Preserve the order of writes to all three views of the same command.
static inline void ClearButton(Character*& player, int button) {
    player->buffered.buttons[button] = 0;
    player->released[button] = 0;
    player->input.buttons[button] = 0;
}

void CBattleManagerBase::ClearAttackInputs() {
    // Keep directional input, dash and card selection (D and A+B).
    for (int i = 0; i < 2; ++i) {
        ClearButton(players[i], 0);
        ClearButton(players[i], 1);
        ClearButton(players[i], 2);
        ClearButton(players[i], 5);
        players[i]->skill_commands = 0;
    }
}

void CBattleManagerBase::ClearInputs() {
    for (int i = 0; i < 2; ++i) {
        players[i]->buffered.horizontal = 0;
        players[i]->input.horizontal = 0;
        players[i]->buffered.vertical = 0;
        players[i]->input.vertical = 0;
        ClearButton(players[i], 0);
        ClearButton(players[i], 1);
        ClearButton(players[i], 2);
        ClearButton(players[i], 3);
        ClearButton(players[i], 4);
        ClearButton(players[i], 5);
        players[i]->skill_commands = 0;
        players[i]->movement_commands = 0;
    }
}
