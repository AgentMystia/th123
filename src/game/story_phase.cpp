#include "battle/battle_manager.h"
#include "background/manager.h"
#include "battle/character.h"
#include "battle/hud.h"
#include "game/scene.h"
#include "game/story_manager.h"
#include "input/menu_result.h"
#include "input/progress.h"

void CBattleManagerStory::SetPhase(int next) {
    phase = next;
    switch (phase) {
    case kIntro:
        damage_penalty = 0;
        time_score = 0;
        card_score = 0;
        player_down = false;
        players[0]->accumulated_damage = 0;
        break;
    case kRoundStart:
        players[0]->RestoreSpirit();
        players[1]->RestoreSpirit();
        info->CreateCenteredEffect(13);
        info->ShowTrackLabel(480);
        break;
    case kFight:
        players[0]->round_ready = false;
        players[1]->round_ready = false;
        break;
    case kRoundEnd:
        players[0]->round_ready = !players[0]->knocked_out;
        players[1]->round_ready = !players[1]->knocked_out;
        if (players[1]->knocked_out) {
            switch (transition) {
            case 0: case 3: info->CreateCenteredEffect(22); break;
            case 1: case 4: info->CreateCenteredEffect(18); break;
            case 2: case 5: info->CreateCenteredEffect(17); break;
            }
        } else if (players[0]->knocked_out) {
            transition = 0;
            info->CreateCenteredEffect(22);
        }
        break;
    case kDialogue: {
        players[0]->round_ready = !players[0]->knocked_out;
        players[1]->round_ready = !players[1]->knocked_out;
        char label[64];
        wsprintfA(label, "Intermission%d", transition);
        g_StoryManager->SeekLabel(label);
        info->CreateCenteredEffect(18);
        break;
    }
    case kMatchEnd:
        if (players[0]->hold_down) {
            if (players[0]->knocked_out == kTimeout) {
                if (g_StoryManager) {
                    if (g_StoryManager->sequence < g_StoryManager->count)
                        RequestScene(kLoadOpponent);
                    else
                        GetGameProgress()->QueueDeckRewards(players[0]->character_id,
                                                            players[0]->used_cards);
                }
            } else {
                GetGameProgress()->QueueDeckRewards(players[0]->character_id,
                                                    players[0]->used_cards);
            }
            info->CreateCenteredEffect(17);
        } else {
            if (g_StoryManager) {
                if (g_StoryManager->sequence >= g_StoryManager->count)
                    GetGameProgress()->QueueDeckRewards(players[0]->character_id,
                                                        players[0]->used_cards);
                else
                    RequestScene(kLoadOpponent);
            }
            if (players[1]->knocked_out != kTimeout)
                info->CreateCenteredEffect(17);
        }
        break;
    case kResults:
        if (players[0]->hold_down) {
            if (players[0]->knocked_out == kTimeout)
                g_StoryManager->SeekLabel("Timeout");
            else if (g_StageId == 6)
                SetPhase(kExit);
            else
                g_StoryManager->SeekLabel("Lose");
        } else {
            if (players[1]->knocked_out == kTimeout)
                g_StoryManager->SeekLabel("Timeout");
            else
                g_StoryManager->SeekLabel("Win");
        }
        break;
    case kExit:
        if (remaining_continues > 0)
            OpenMenu(new CMenuContinue(this));
        else
            OpenMenu(new CMenuEnd(this));
        break;
    }
    phase_frame = 0;
}
