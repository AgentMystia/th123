#include "input/progress.h"
#include "game/match.h"
#include "game/mode.h"

void GameProgress::RecordStoryCard(int opponent_id, int player_id, int card_id) {
    if (GameMode() != kStoryMode || ReplayMode() == kReplayPlayback) {
        return;
    }
    for (StoryCards::iterator it = story_cards[opponent_id].begin();
         it != story_cards[opponent_id].end(); ++it) {
        if (it->player_id == player_id && it->card_id == card_id) {
            ++it->attempts;
            return;
        }
    }
}

void GameProgress::CompleteStoryCard(int opponent_id, int player_id, int card_id, int time) {
    if (GameMode() != kStoryMode || ReplayMode() == kReplayPlayback) {
        return;
    }
    for (StoryCards::iterator it = story_cards[opponent_id].begin();
         it != story_cards[opponent_id].end(); ++it) {
        if (it->player_id == player_id && it->card_id == card_id) {
            ++it->captures;
            if (time > it->best_time) {
                it->best_time = time;
            }
            return;
        }
    }
}
