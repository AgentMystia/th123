#include "game/arcade.h"
#include "background/manager.h"
#include "battle/match_setup.h"
#include "core/random.h"
#include "game/character_manager.h"
#include "game/character_stage.h"
#include "game/scene.h"
#include "input/profile.h"
#include "sound/track.h"

signed char CharacterStage(int character) {
    return g_CharacterStages.find(character)->second;
}

signed char CharacterTrack(int character) {
    return g_CharacterTracks.find(character)->second;
}

void CBattleManagerArcade::ChooseStage(MatchSetup* match) {
    if (match->players[0].character == kRemilia) {
        for (CardDeck::iterator it = match->players[0].deck.begin();
             it != match->players[0].deck.end(); ++it) {
            if (*it == 6)
                return;
        }
        if (match->stage != 14 && match->stage != 16 && match->stage != 34) {
            switch (RandomRange(3)) {
            case 0: match->stage = 14; break;
            case 1: match->stage = 16; break;
            case 2: match->stage = 34; break;
            }
        }
    }
}

void CBattleManagerArcade::PrepareOpponent() {
    if (!remaining.empty()) {
        int character = remaining.front();
        MatchSetup* match = GetMatchSetup();
        match->players[1].character = character;
        match->players[1].palette = match->players[0].character == character;
        match->stage = CharacterStage(character);
        ChooseStage(match);
        match->music = CharacterTrack(character);
        Profile(1)->LoadDefaultDeck(&match->players[1].deck, character);
        RequestScene(kLoadOpponent);
    }
}

void CBattleManagerArcade::StartOpponent() {
    MatchSetup* match = GetMatchSetup();
    g_BackgroundManager->Reset();
    ChangeStage(match->stage, 0);
    char path[MAX_PATH];
    wsprintfA(path, "data/bgm/st%02d.ogg", match->music);
    CueStageTrack(path);
    g_CharacterManager->Release(1);
    g_CharacterManager->Swap(1, CharacterManager::kOpponentReserve);
    round_index = 0;
    InitializePlayers();
    ++match_number;
    remaining.pop_front();
}
