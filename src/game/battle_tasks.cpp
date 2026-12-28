#include "game/scene_tasks.h"

#include "background/manager.h"
#include "battle/battle_manager.h"
#include "battle/match_setup.h"
#include "game/character_manager.h"
#include "game/story_manager.h"

StoryManager* g_StoryManager;

void LoadOpponent() {
    PlayerInfo* player = &GetMatchSetup()->players[1];
    if (g_StoryManager) {
        g_StoryManager->PrepareOpponent(player);
    }
    g_CharacterManager->Load(CharacterManager::kOpponentReserve, player, false);
}

void ResetBattle() {
    g_BackgroundManager->Reset();
    g_CharacterManager->Reset();
    g_BattleManager->Reset();
}
