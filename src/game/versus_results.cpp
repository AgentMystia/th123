#include "game/versus.h"
#include "battle/character.h"
#include "core/character_name.h"
#include "core/random.h"

// ScoreRound enters the match-end sequence with one defeated player.
void CBattleManager::PrepareResults() {
    char path[32];
    int loser;
    for (int i = 0; i < 2; ++i) {
        if (players[i]->hold_down) {
            int winner = players[i]->opponent->character_id;
            loser = players[i]->character_id;
            wsprintfA(path, "data/scenario/%s/win.txt", CharacterName(winner));
            results.Load(path);
            results.AddCharacter("win", CharacterName(winner), players[i]->opponent->player_index,
                                 160, 0, 160, 160, 255);
            results.AddCharacter("lose", CharacterName(loser), players[i]->player_index,
                                 160, 0, 160, 160, 255);
            break;
        }
    }

    char patterns[4][64];
    wsprintfA(patterns[0], "%sR%%d", CharacterName(loser));
    wsprintfA(patterns[1], "%sU%%d", CharacterName(loser));
    wsprintfA(patterns[2], "%s%%d", CharacterName(loser));
    wsprintfA(patterns[3], "common%%d");

    const int weights[] = { 1, 6, 3, 10 };
    // Only a random rejection deducts weight. A missing label zero falls
    // through without changing the range of the next draw.
    int remaining = 10;
    for (int i = 0; i < 4; ++i) {
        if (remaining > 0 && static_cast<int>(RandomRange(remaining)) >= weights[i]) {
            remaining -= weights[i];
            continue;
        }
        for (int n = 0; n < 128; ++n) {
            char label[32];
            wsprintfA(label, patterns[i], n);
            if (!results.SeekLabel(label)) {
                if (n) {
                    wsprintfA(label, patterns[i], RandomRange(n));
                    results.SeekLabel(label);
                    return;
                }
                break;
            }
        }
    }
}
