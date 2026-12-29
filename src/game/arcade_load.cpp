#include "game/arcade.h"
#include "battle/match_setup.h"
#include "core/random.h"
#include "game/character_stage.h"
#include "input/profile.h"
#include "input/progress.h"
#include "io/game_config.h"

#include <deque>

namespace {

typedef std::deque<CharacterId> Roster;

// Draw seven opponents without replacement. The last two fights always
// form a pair, with one of three routes when the extra roster is installed.
__forceinline void DrawOpponents(Roster& roster, std::list<CharacterId>& order) {
    for (int i = 0; i < 7; ++i) {
        int index = RandomRange(roster.size());
        order.push_back(*(roster.begin() + index));
        roster.erase(roster.begin() + index);
    }
}

} // namespace

void CBattleManagerArcade::Load(MatchSetup* match) {
    Roster roster;
    remaining.clear();
    if (IsStandalone()) {
        CharacterId pool[] = { kReimu, kMarisa, kAlice, kPatchouli, kSanae, kChirno, kMeirin };
        roster.clear();
        for (int i = 0; i < 7; ++i)
            roster.push_back(pool[i]);
        DrawOpponents(roster, remaining);
        remaining.push_back(kUtsuho);
        remaining.push_back(kSuwako);
    } else {
        CharacterId pool[] = {
            kReimu, kMarisa, kSakuya, kAlice, kPatchouli, kYoumu, kRemilia, kYuyuko,
            kUdonge, kAya, kKomachi, kSanae, kChirno, kMeirin
        };
        roster.clear();
        for (int i = 0; i < 14; ++i)
            roster.push_back(pool[i]);
        DrawOpponents(roster, remaining);
        CharacterId eighth[] = { kUtsuho, kIku, kYukari };
        CharacterId ninth[] = { kSuwako, kTenshi, kSuika };
        int route = RandomRange(3);
        remaining.push_back(eighth[route]);
        remaining.push_back(ninth[route]);
    }

    match->players[1].character = remaining.front();
    match->players[1].palette = match->players[0].character == match->players[1].character;
    remaining.pop_front();
    Profile(1)->LoadDefaultDeck(&match->players[1].deck, match->players[1].character);
    match->stage = CharacterStage(match->players[1].character);
    ChooseStage(match);
    match->music = CharacterTrack(match->players[1].character);
    match_number = 1;
    waiting = false;
    rewards = 0;
    GetGameProgress()->ClearRewards();
    CBattleManager::Load(match);
}
