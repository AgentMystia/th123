#include "game/mode.h"
#include "battle/match_setup.h"

#include <assert.h>

int main() {
    assert(GameMode() == 0 && ReplayMode() == 0);
    assert(!CurrentNetwork());
    MatchSetup* setup = GetMatchSetup();
    assert(setup == &g_MatchSetup);
    assert(setup->players[0].deck.empty() && setup->players[1].deck.empty());
    setup->players[0].deck.push_back(123);
    assert(setup->players[0].deck.front() == 123 && setup->players[1].deck.empty());
    setup->players[0].deck.clear();
    setup->seed = 0x12345678;
    SetReplayMode(1);
    assert(ReplayMode() == 1 && GameMode() == 0);
    assert(GetMatchSetup()->seed == 0x12345678);
    SetReplayMode(0);
    assert(ReplayMode() == 0);
    return 0;
}
