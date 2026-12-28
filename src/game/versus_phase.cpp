#include "game/versus.h"
#include "battle/character.h"
#include "battle/info_manager.h"
#include "game/match.h"
#include "game/mode.h"
#include "input/menu_result.h"
#include "input/progress.h"

void CBattleManager::SetPhase(int next) {
    phase = next;
    switch (phase) {
    case kRoundStart:
        players[0]->RestoreSpirit();
        players[1]->RestoreSpirit();
        g_InfoManager->CreateCenteredEffect(round_index + 10);
        if (!round_index)
            g_InfoManager->ShowTrackLabel(390);
        players[0]->hp = players[0]->max_hp;
        players[1]->hp = players[1]->max_hp;
        break;
    case kFight:
        players[0]->round_ready = false;
        players[1]->round_ready = false;
        break;
    case kRoundEnd:
        players[0]->round_ready = !players[0]->knocked_out;
        players[1]->round_ready = !players[1]->knocked_out;
        g_InfoManager->CreateCenteredEffect(16);
        break;
    case kMatchEnd:
        if (players[0]->round_score >= 2)
            players[0]->round_ready = !players[0]->knocked_out;
        if (players[1]->round_score >= 2)
            players[1]->round_ready = !players[1]->knocked_out;
        g_InfoManager->CreateCenteredEffect(17);
        break;
    case kResults:
        if (players[0]->hold_down)
            GetGameProgress()->QueueSystemReward(players[0]->character_id);
        if (players[1]->hold_down)
            GetGameProgress()->QueueSystemReward(players[1]->character_id);
        switch (GameMode()) {
        case kVersusCpuMode:
        case kHostMode:
            GetGameProgress()->QueueDeckRewards(players[0]->character_id, players[0]->used_cards);
            GetGameProgress()->QueueWeightedRewards(players[1]->character_id, players[1]->used_cards);
            break;
        case kVersusPlayerMode:
            GetGameProgress()->QueueDeckRewards(players[0]->character_id, players[0]->used_cards);
            GetGameProgress()->QueueDeckRewards(players[1]->character_id, players[1]->used_cards);
            break;
        case kClientMode:
            GetGameProgress()->QueueWeightedRewards(players[0]->character_id, players[0]->used_cards);
            GetGameProgress()->QueueDeckRewards(players[1]->character_id, players[1]->used_cards);
            break;
        }
        PrepareResults();
        break;
    case kExit:
        OpenMenu(new CMenuEnd(this));
        break;
    }
    phase_frame = 0;
}
