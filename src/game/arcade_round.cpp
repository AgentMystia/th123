#include "game/arcade.h"
#include "battle/character.h"
#include "battle/info_manager.h"
#include "battle/screen_fade.h"
#include "game/scene.h"
#include "input/menu_result.h"
#include "input/progress.h"
#include "sound/track.h"

void CBattleManagerArcade::ScoreRound() {
    if (players[0]->knocked_out) {
        if (players[1]->knocked_out) {
            players[0]->round_score = players[1]->round_score = 1;
            round_index = 2;
            SetPhase(kRoundEnd);
        } else {
            ++players[1]->round_score;
            if (players[1]->round_score == 2) {
                players[0]->hold_down = true;
                round_index = 2;
                SetPhase(kMatchEnd);
            } else {
                ++round_index;
                SetPhase(kRoundEnd);
            }
        }
    } else if (players[1]->knocked_out) {
        ++players[0]->round_score;
        if (players[0]->round_score == 2) {
            players[1]->hold_down = true;
            round_index = 2;
            SetPhase(kMatchEnd);
        } else {
            ++round_index;
            SetPhase(kRoundEnd);
        }
    }
}

void CBattleManagerArcade::SetPhase(int next) {
    phase = next;
    switch (phase) {
    case kMatchEnd:
        g_InfoManager->CreateCenteredEffect(17);
        if (players[1]->hold_down) {
            GetGameProgress()->QueueSystemReward(players[1]->character_id);
            if (players[1]->round_score)
                ++rewards;
            else
                rewards += 2;
            PrepareOpponent();
        } else {
            GetGameProgress()->QueueSystemReward(players[0]->character_id);
        }
        break;
    case kExit:
        GetGameProgress()->QueueDeckRewards(players[0]->character_id, players[0]->used_cards);
        for (int i = 0; i < rewards; ++i)
            GetGameProgress()->QueueRandomReward();
        OpenMenu(new CMenuEnd(this));
        break;
    default:
        CBattleManager::SetPhase(next);
        break;
    }
    phase_frame = 0;
}

int CBattleManagerArcade::UpdateResults() {
    if (waiting) {
        if (!IsFadingOut() && !PendingScene()) {
            StartOpponent();
            FadeIn(0xff000000, 60);
            waiting = false;
        }
    } else {
        UpdateInputs();
        ClearInputs();
        if (g_InfoManager->slide_time < 30)
            ++g_InfoManager->slide_time;
        if (results.Update() <= 0) {
            if (!remaining.empty() && !players[0]->hold_down) {
                FadeOutStageTrack(1000, 0);
                FadeOut(0xff000000, 60);
                waiting = true;
            } else {
                SetPhase(kExit);
            }
        }
        UpdateCharacters();
        AdvanceCharacters();
        FinishFrame();
    }
    return 0;
}
