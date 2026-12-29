#include "battle/battle_manager.h"
#include "battle/character.h"
#include "battle/hud.h"
#include "game/story_manager.h"
#include "input/progress.h"

namespace {

__forceinline void ScoreDamage(int damage, int& penalty) {
    if (damage > 5000)
        penalty = -3;
    else if (damage > 2500)
        penalty = -2;
    else if (damage > 0)
        penalty = -1;
}

} // namespace

void CBattleManagerStory::ScoreRound() {
    // A lost life and a cleared card can coincide. A dialogue or the end
    // of the match takes precedence over the usual recovery phase.
    bool end_round = false;
    if (players[0]->knocked_out) {
        player_down = true;
        if (players[0]->round_score <= 0) {
            players[0]->hold_down = true;
            players[1]->ShowStoryCard(0);
            players[1]->story_time = -1;
            if (g_StoryManager) {
                transition = static_cast<char>(g_StoryManager->NextPhase());
                if (transition == 3 || transition == 4 || transition == 5)
                    players[0]->knocked_out = kTimeout;
                GetGameProgress()->QueueSystemReward(players[0]->character_id);
            }
            SetPhase(kMatchEnd);
            return;
        }
        --players[0]->round_score;
        end_round = true;
    }

    if (players[1]->knocked_out) {
        if (players[1]->story_duration > 0) {
            if (!players[1]->story_card_captured || player_down) {
                players[1]->story_card_captured = false;
                --card_score;
            }
            if (!players[1]->story_time)
                --time_score;
        }
        player_down = false;
        if (players[1]->knocked_out == kTimeout) {
            ScoreDamage(players[0]->accumulated_damage, damage_penalty);
            if (g_StoryManager)
                g_StoryManager->scenario.results.Adjust(damage_penalty, time_score, card_score);
            SetPhase(kMatchEnd);
            return;
        }
        if (players[1]->NextStoryCard()) {
            transition = static_cast<char>(g_StoryManager->NextPhase());
            if (transition >= 10) {
                SetPhase(kDialogue);
                info->BindOpponent();
                return;
            }
            info->BindOpponent();
            end_round = true;
        } else {
            ScoreDamage(players[0]->accumulated_damage, damage_penalty);
            players[1]->hold_down = true;
            if (g_StoryManager)
                g_StoryManager->scenario.results.Adjust(damage_penalty, time_score, card_score);
            players[0]->knocked_out = 0;
            players[0]->hold_down = false;
            GetGameProgress()->QueueSystemReward(players[1]->character_id);
            SetPhase(kMatchEnd);
            return;
        }
    }
    if (end_round) {
        SetPhase(kRoundEnd);
    }
}
